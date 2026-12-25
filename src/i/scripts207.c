/* level scripts, 0x207330 - 0x20AFFF */
#include <math.h>
#include <string.h>
#include "i.h"
#include "../g/scripts.h"
#include "game.h"
#include "text.h"
#include "draw.h"
#include "physics.h"
#include "rooms.h"
#include "../d/particle.h"
#include "actors.h"
#include "effects.h"
#include "maths.h"
#include "model.h"
#include "weapons.h"
#include "texture.h"
#include "system.h"
#include "level.h"
#include "paths.h"
#include "sound.h"
#include "nearby.h"
#include "propcalls.h"
#include "chrcalls.h"
#include "gamecalls.h"
#include "worldcalls.h"
#include "loadList.h"
#include "uicalls.h"


void sub_148A10(unsigned int a, int b, char *text, float d, int e);


/* fade between two looping sounds */
typedef struct SoundFade { int soundA, soundB; float level; } SoundFade;

static SoundFade *dword_75C044;
/* the same with the tick of the last message in front */
typedef struct HintState { int tick; float level; int soundA, soundB; } HintState;
static HintState *dword_75C080;
#define ALIGN16(x) (((x) + 15) & ~15)

void lastEmitterSetLength(float length);
void sub_1FF580(Vec3 *a, Vec3 *b, float width, unsigned int colour, int texture);
void sub_370E90(void);
void sub_209E40(void);
void sub_209E10(void);
void sub_209640(Prop *prop);
void sub_209FC0(Prop *prop);
void sub_20AA00(Prop *prop, Prop *user);
void sub_20BFB0(Prop *prop);
void sub_20B1E0(Prop *prop);
void sub_20B3B0(Prop **p);
void sub_370B20(Prop *prop, PropSetup *setup);
void sub_209270(Prop *prop);
void sub_20B120(Damage *hit);
extern int dword_5051D8[5];

extern EmitterDef  dword_78DC40;
extern ParticleDef dword_78DBA0;
extern int dword_504C00[6][2];
static int dword_75C084;

/* what the level keeps; only the part used here */
typedef struct LevelState208 {
    int   texture;              /* 0x000 render target */
    float level;                /* 0x004 */
    int   soundA, soundB, soundC;   /* 0x008 */
    ParticleDef particles[4];   /* 0x014 */
    EmitterDef emitters[4];     /* 0x224 */
    int   ticked;               /* 0x554 tick at which sub_20AA40 last ran */
    int   drawn;                /* 0x558 tick at which sub_20AD30 last drew */
    int   screen;               /* 0x55C which of the two camera screens is drawn next */
    int   numDown;              /* 0x560 */
    int   down[6];              /* 0x564 0 not seen, 1 seen, 2 gone, for 'SW00' to 'SW05' */
} LevelState208;
ASSERT_SIZE(LevelState208, 1404);
static LevelState208 *dword_75C090;
extern CsPak dword_505100[1], dword_505118[1];
void sub_1F1040(void);
/* section of the level that sub_208030 hears of; the bits are guesses */
typedef struct SectionState {
    int   objective;            /* 0x00 */
    int   unk04;
    unsigned short unk08:10;    /* 0x08 */
    unsigned short place:5;     /* a path node of dword_504C30 */
    unsigned short started:1;
} SectionState;
extern int dword_504C30[5];     /* path nodes */

void sub_207250(void)
{
    dword_75C044 = memAlloc(ALIGN16(sizeof(SoundFade)), 1);
    sub_45590(30);
    sub_45590(31);
}

void sub_207270(void)
{
    memset(dword_75C044, 0, sizeof(dword_75C044));
    dword_75C044->soundB = -1;
    dword_75C044->soundA = -1;
    if (g_gameFlags & 0x40) {
        g_pathNodes[sub_9CC40(1010)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1151)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1158)].flags |= 0x20000;
        g_pathNodes[sub_9CC40(1021)].flags |= 0x20000;
    }
}

void sub_207330(Prop *prop)
{
    prop->timer += dword_4E794C * (1.0f / dword_4E8CEC) * 32.0f;
    sub_153F90(prop->timer, 0.0f, 360.0f);
    prop->flags |= 0x200000;
    prop->flags018 |= 2;
    prop->pos.y = (float)sin(DEG(prop->timer)) * 0.5f + prop->unk0A8.y;
}

/* the original tests `!flags & 0x40`, which is never true */
void sub_2073C0(Prop *prop)
{
    switch (prop->modelNum) {
    case 101:
        if (!g_gameFlags & 0x40) {
            sub_A5CE0(prop, 3, sub_207330);
            sub_966E0(prop->obj, 1, 0.0f);
        }
        break;
    case 102:
        if (!g_gameFlags & 0x40) {
            sub_A5CE0(prop, 3, sub_207330);
            sub_966E0(prop->obj, 1, 0.0f);
        }
        break;
    }
}

int sub_207440(Prop *prop)
{
    return prop->roomNum != 41;
}

/* fade to the second sound while the test is true for every local player */
static void sub_207450(int (*test)(Prop *))
{
    int all = 1;
    int i;
    float level;

    for (i = 0; i < g_numPlayers && all; i++) {
        if (g_players[i].controller > -1)
            all &= test(g_players[i].prop);
    }
    if (all) {
        level = (1.0f / dword_4E8CEC) * 0.8f;
    } else {
        level = (1.0f / dword_4E8CEC) * 0.8f;
        level = 0.0f - level;
    }
    dword_75C044->level = level + dword_75C044->level;
    dword_75C044->level = MAX(0.0f, MIN(1.0f, dword_75C044->level));
    sub_468A0(&dword_75C044->soundA, 0, 31, dword_75C044->level, 50.0f, 1.0f, 0);
    sub_468A0(&dword_75C044->soundB, 0, 30, 1.0f - dword_75C044->level, 50.0f, 1.0f, 0);
}

void sub_207580(void)
{
    sub_207450(sub_207440);
}

void sub_207590(Prop **p)
{
    p[0]->health = -1.0f;
}

void sub_2075B0(Damage *hit)
{
    if (hit->unk14 >= 16 && hit->unk14 <= 19) {
        hit->target->health = -1.0f;
    } else if (hit->attacker->player && hit->attacker->player->controller >= 0
               && dword_7DE318 - dword_75C080->tick > 20 * dword_4E8CEC) {
        sub_12D350(hit->attacker->player->controller, 3, sub_3D7B0(4580), 0.0f);
        dword_75C080->tick = dword_7DE318;
    }
}

void sub_207640(Prop *prop, PropSetup *setup)
{
    switch (prop->modelNum) {
    case 143:
        prop->obj->shownParts |= 2;
        prop->obj->shownParts &= ~4;
        switch (setup->unk00) {
        case 'TRM1':
            prop->obj->shownParts |= 8;
            break;
        case 'TRM2':
            prop->obj->shownParts |= 0x10;
            break;
        }
        break;
    case 134:
    case 139:
        prop->flags |= 1;
        break;
    case 140:
        sub_9E720(prop, sub_2075B0);
        prop->obj->shownParts |= 2;
        prop->flags |= 0x11;
        prop->flags09C |= 0x100000;
        prop->health = 100.0f;
        break;
    case 133:
        sub_966E0(prop->obj, 37, 1.0f);
        prop->flags |= 0x70;
        sub_9E720(prop, sub_207590);
        break;
    }
}

void sub_207740(void)
{
    emitterDefInit(&dword_78DC40, 0, 0, 1, 1.0f, 809, 0, 1.0f);
    sub_111680(0xFFA00000, 255, 0, 1.0f, 0.0f, 0.0f, 0.9f);
    sub_1117D0(127, 0.6f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.7f);
    sub_111920(0.001f, 0.75f, 1.2f, 0.0f);
    sub_1117F0(2.0f, 0.04958f, 10.0f, 0.1f, 1.0f, 8.0f);
    sub_111960(100.0f);
    particleDefInit(&dword_78DBA0, (int)&dword_78DC40, 0, 1, 3.0f, 0.0f, 0.01f);
    sub_111510(12.0f, 0.0f, 30.0f, 0.0f);
}

static __inline float randomSigned(void)
{
    return (randf() - 0.5f) * 2.0f;
}

#define SQ(x) ((x) * (x))

/* now and then a spark in a random direction, if the camera is far enough away */
void sub_207830(void)
{
    if (syncRand() % (unsigned int)(dword_4E8CEC * 1.2f) < (unsigned int)dword_4E7944) {
        Vec3 hit, normal, dir, start;

        hit.x = 17.8f;
        hit.y = -0.6f;
        hit.z = -7.03f;
        normal.x = 0.0f;
        normal.y = 1.0f;
        normal.z = 0.0f;
        start.x = -18.1f;
        start.y = 25.01f;
        start.z = -1.02f;
        dir.x = randomSigned();
        dir.y = randomSigned();
        dir.z = randomSigned();
        if (dir.y > 0.0f)
            dir.y = 0.0f - dir.y;
        if (sub_88C60(6, &start, &dir, 1, &hit, &normal, 0, 0x2010018, 0, 0) && normal.y > 0.1f) {
            if (SQ(hit.x - dword_7B0CC0->unk27C.x) + SQ(hit.y - dword_7B0CC0->unk27C.y) + SQ(hit.z - dword_7B0CC0->unk27C.z) > 400.0f) {
                hit.x += normal.x * 0.1f;
                hit.y += normal.y * 0.1f;
                hit.z += normal.z * 0.1f;
                sub_EFBD0(37, 0, &hit, &normal, 0, 0, 0.0f, 1);
            }
        }
    }
}

static Emitter *dword_75C060[2];
static Vec3 dword_75C048[2];    /* their positions */
static Vec3 dword_75C068[2];    /* and speeds */

/* two meteors far away that start at random */
void sub_207A70(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (syncRand() % (14 * dword_4E8CEC) < (unsigned int)dword_4E7944 && !emitterValid(dword_75C060[i])) {
            Vec3 rot;
            float angle, turn;
            int n;

            rot.x = 1.0f;
            rot.y = 0.0f;
            rot.z = 0.0f;
            angle = randf() * 0.7853982f;
            n = (int)(angle * 325.94931f + 0.5f);
            dword_75C048[i].x = dword_7A38A0[(n + 512) & 0x7FF] * 500.0f - 20.0f;
            dword_75C048[i].y = 182.5f;
            dword_75C048[i].z = dword_7A38A0[n & 0x7FF] * 500.0f - 2.5f;
            turn = (randf() - 0.5f) * 0.7853982f + angle;
            if (turn > 3.1415927f)
                turn -= 6.2831855f;
            if (turn < -3.1415927f)
                turn += 6.2831855f;
            dword_75C068[i].x = cosineOf(turn) * -35.0f;
            dword_75C068[i].y = 0.0f;
            dword_75C068[i].z = sineOf(turn) * -35.0f;
            sub_111AE0(&dword_75C060[i], &dword_78DBA0, 0, &dword_75C048[i], &rot);
        }
        if (emitterValid(dword_75C060[i])) {
            float dt = dword_4E7944 * (1.0f / dword_4E8CEC);

            dword_75C068[i].y -= dt * 0.1f;
            dword_75C048[i].x += dword_75C068[i].x * dt;
            dword_75C048[i].y += dword_75C068[i].y * dt;
            dword_75C048[i].z += dword_75C068[i].z * dt;
            emitterSetPos(dword_75C060[i], &dword_75C048[i]);
        }
    }
}

/* blow up the wall and open the paths through it */
void sub_207D10(void)
{
    Prop *wall = propFindByName('WALL');
    Vec3 pos, dir;
    int i;

    pos.x = 5.83f;
    pos.y = 2.66f;
    pos.z = 29.54f;
    dir.x = 0.75f;
    dir.y = 0.67f;
    dir.z = 0.06f;
    if (dword_7B0CC0 && dword_7B0CC0->unk27C.x < 1.25f) {
        dir.x = -0.75f;
        pos.x = -2.17f;
    }
    sub_EFBD0(38, 0, &pos, &dir, 0, 0, 0.0f, 1);
    sub_46A00(1619, 0.3f, 0.95f, 1.05f);
    wall->obj->shownParts &= ~2;
    wall->obj->shownParts |= 4;
    for (i = 0; i < 6; i++) {
        PathLink *link = sub_9D780(&g_pathNodes[sub_9CC40(dword_504C00[i][0])], &g_pathNodes[sub_9CC40(dword_504C00[i][1])]);
        if (link)
            link->flags |= 0x10000;
    }
    sub_879E0(42);
}

void sub_207E60(void)
{
    int i;

    propFindByName('WALL')->obj->shownParts |= 2;
    for (i = 0; i < 6; i++) {
        PathLink *link = sub_9D740(&g_pathNodes[sub_9CC40(dword_504C00[i][0])], &g_pathNodes[sub_9CC40(dword_504C00[i][1])]);

        if (link)
            link->flags &= ~0x10000;
    }
    sub_879C0(42);
}

void sub_207EE0(void)
{
    int i;

    memset(dword_75C080, 0, sizeof(*dword_75C080));
    dword_75C080->soundA = -1;
    dword_75C080->soundB = -1;
    if (byte_7DE455 == 3) {
        dword_75C080->tick = -1000;
        sub_207740();
        for (i = 0; i < 2; i++)
            emitterHandleInit(&dword_75C060[i]);
    }
}

void sub_207F30(void)
{
    dword_75C080 = memAlloc(ALIGN16(sizeof(HintState)), 1);
    sub_45590(3187);
}

void sub_207F50(void)
{
    if (byte_7DE455 == 2)
        sub_207D10();
    else
        sub_207E60();
}

/* 1 when the kind of the node, or its number, is one of those listed */
static int sub_207F70(int node)
{
    switch (sub_9D4A0(pathGetNode(node))) {
    case 15:
        return sub_9A4C0(node) == 1383;
    case 17:
        return sub_9A4C0(node) == 1353;
    case 37:
        return sub_9A4C0(node) == 1259;
    case 33:
        return sub_9A4C0(node) == 1197;
    case 8:
    case 10:
    case 20:
    case 24:
    case 25:
    case 26:
    case 38:
    case 39:
    case 46:
        return 1;
    }
    return 0;
}

/* what happens in the level when a section begins (0, 1), ends (15) */
void sub_208030(SectionState *section, unsigned int event, Prop *who)
{
    switch (section->objective) {
    case 0:
        if (event == 15) {
            Vec3 dir;
            Prop *wall;

            dir.x = 0.0f;
            dir.y = 1.0f;
            dir.z = 0.0f;
            wall = propFindByName('WALL');
            if (wall) {
                sub_1129B0(wall);
                sub_EFBD0(28, 0, &wall->pos, &dir, 0, 0, 0.0f, 1);
                sub_21800(1619, &wall->pos);
                sub_207D10();
            }
        } else if (event == 0) {
            Vec3 dir;

            dir.x = 0.0f;
            dir.y = 1.0f;
            dir.z = 0.0f;
            if (who) {
                sub_EFBD0(1, 0, &who->pos, &dir, 0, 0, 0.0f, 1);
                propFree(who);
            }
        }
        break;
    case 1:
        if (event == 15) {
            propDataClearFlags(sub_B2350('DOR1'), 2);
            propDataSetFlags(sub_B2350('DOR1'), 0x400);
        } else if ((event == 0 || event == 1) && !section->started) {
            int i;

            for (i = 0; i < g_numPlayers; i++)
                if (g_players[i].controller > -1)
                    sub_148A10(g_players[i].controller, 3, sub_3D7B0(4583), 0.0f, sub_461C0(4583));
        }
        break;
    case 3:
        if (event == 15) {
            Prop *prop = sub_227980(4, 133, 0);
            Prop *portal = propFindByName('PRWL');
            PathNode *node;

            propDataClearFlags(sub_B2350('DOR6'), 2);
            propDataSetFlags(sub_B2350('DOR6'), 0x400);
            node = sub_9CCA0(dword_504C30[section->place % 5u]);
            if (node && prop && portal) {
                prop->pos.x = node->pos.x;
                prop->pos.y = node->pos.y;
                prop->pos.z = node->pos.z;
                prop->unk0C4 = prop->heading = node->heading;
                prop->roomNum = node->room;
                if (node->flags & 0x800)
                    prop->unk110 = sub_9CC40(node->index);
                else
                    prop->unk110 = pathGetNodeNum(node);
                portal->pos.x = node->pos.x;
                portal->pos.y = node->pos.y;
                portal->pos.z = node->pos.z;
                portal->heading = mathWrap(node->heading + 180.0f, 0.0f, 360.0f);
                portal->roomNum = node->room;
            }
        }
        break;
    case 4:
        if (event == 15) {
            Prop *prop = sub_227980(4, 133, 0);

            if (prop)
                sub_966E0(prop->obj, 91, 1.0f);
        }
        break;
    }
}

/* as sub_207450 */
void sub_208360(void)
{
    int all = 1;
    int i;
    float level, raised;

    for (i = 0; i < g_numPlayers && all; i++) {
        if (g_players[i].controller > -1) {
            Prop *prop = g_players[i].prop;
            all &= sub_207F70(prop->chr->node);
        }
    }
    if (all) {
        level = (1.0f / dword_4E8CEC) * (4.0f / 3.0f);
    } else {
        level = (1.0f / dword_4E8CEC) * (4.0f / 3.0f);
        level = 0.0f - level;
    }
    dword_75C080->level += level;
    raised = dword_75C080->level;
    dword_75C080->level = MAX(0.0f, MIN(1.0f, raised));
    sub_468A0(&dword_75C080->soundA, 0, 23, dword_75C080->level, 50.0f, 1.0f, 0);
    sub_468A0(&dword_75C080->soundB, 0, 22, 1.0f - dword_75C080->level, 50.0f, 1.0f, 0);
}

void sub_2084A0(void)
{
    sub_208360();
    if (byte_7DE455 == 3) {
        sub_207A70();
        sub_207830();
    }
}

void sub_2084C0(Damage *hit)
{
    if (sub_227400(2) && !sub_2273C0(2)) {
        if (!hit->attacker || !hit->attacker->player)
            hit->amount = 0.0f;
    }
    sub_BC520(hit);
}

static void sub_208550(Prop *prop)
{
    if (prop && (modelIsPlaying(prop, 2760) || modelIsPlaying(prop, 2764))) {
        if (sub_61570(prop, 0x8000)) {
            Chr *chr = prop->chr;
            chr->unk094 = 8;
            chr->unk54C[0] = 0;
            sub_1BA220(chr, 3, 1000);
        }
    }
}

/* give characters the gun that goes with the animation they are playing */
void sub_2085B0(void)
{
    Prop *os01 = sub_15BA10('OS01');
    Chr *player = sub_277FE0();
    Prop *prop;

    sub_208550(sub_15BA10('MT01'));
    sub_208550(sub_15BA10('MT02'));
    sub_208550(sub_15BA10('MT03'));
    if (os01 && sub_61570(os01, 1) && modelGetAnimSlot(os01)->anim == 2612) {
        Chr *chr = os01->chr;
        chr->unk094 = 36;
        chr->unk54C[0] = 0;
        sub_1BA220(chr, 41, 1000);
    }
    prop = sub_15BA10('MT07');
    if (prop && sub_61570(prop, 1) && modelGetAnimSlot(prop)->anim == 2612) {
        Chr *chr = prop->chr;
        chr->unk094 = 36;
        chr->unk54C[0] = 0;
        sub_1BA220(chr, 41, 1000);
    }
    if (player && player->prop) {
        prop = player->prop;
        if (modelIsPlaying(prop, 2623)) {
            if (sub_61570(prop, 0x4000)) {
                player->unk094 = 0;
                player->unk54C[8] = 0;
            }
            if (sub_61570(prop, 1)) {
                player->unk094 = 65;
                player->unk54C[0] = 0;
                player->unk54C[65] = 1;
            }
            if (sub_61570(prop, 2)) {
                player->unk094 = 0;
                player->unk54C[65] = 0;
            }
        }
        if (modelIsPlaying(prop, 2632) && sub_61570(prop, 1)) {
            player->unk094 = 0;
            player->unk54C[8] = 0;
        }
        if (modelIsPlaying(prop, 2630) && sub_61570(prop, 1)) {
            player->unk094 = 8;
            player->unk54C[0] = 0;
            sub_1BA220(player, 3, 1000);
        }
        if (modelIsPlaying(prop, 2639) && sub_61570(prop, 1)) {
            player->unk094 = 0;
            player->unk54C[8] = 0;
        }
        if (modelIsPlaying(prop, 2640) && sub_61570(prop, 1)) {
            player->unk094 = 8;
            player->unk54C[0] = 0;
            sub_1BA220(player, 3, 1000);
        }
    }
}

/* the eighth objective is met when all six have been seen and are gone */
void sub_208810(void)
{
    Prop *prop[6];
    int i;

    prop[0] = sub_15BA10('SW00');
    prop[1] = sub_15BA10('SW01');
    prop[2] = sub_15BA10('SW02');
    prop[3] = sub_15BA10('SW03');
    prop[4] = sub_15BA10('SW04');
    prop[5] = sub_15BA10('SW05');
    for (i = 0; i < 6; i++) {
        if (prop[i]) {
            if (dword_75C090->down[i] == 0)
                dword_75C090->down[i] = 1;
        } else if (dword_75C090->down[i] == 1) {
            dword_75C090->down[i] = 2;
            dword_75C090->numDown++;
        }
    }
    if (dword_75C090->numDown == 6)
        sub_2274C0(8, 0.0f);
}

/* the smaller half of a beam's state, 24 bytes: Prop.data of the models 1248 and 1249 */
typedef struct BeamState {
    float wait;                 /* 0x00 seconds it stays off, after somebody came near its line */
    int   state;                /* 0x04 0 on, 1 and 2 flickering, 3 out */
    float flicker;              /* 0x08 seconds to the next change between 1 and 2 */
    float time;                 /* 0x0C since it was hit */
    float pitch, pitchTo;       /* 0x10 of its sound */
} BeamState;

#define RANDOM (syncRand() * (1.0f / 4294967296.0f))

static __inline float dot(Vec3 *a, Vec3 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* somewhere along an axis of a box */
static __inline float spread(Vec3 *size, Vec3 *axis)
{
    return (((RANDOM - 0.5f) * (((size->x * axis->x) + (size->z * axis->z)) + (size->y * axis->y))) * 2.0f);
}

/* the box that a shot destroys: its beams go out, then it smokes until its time is over */
void sub_2092A0(Prop *prop)
{
    if (prop->health == 0.0f && prop->timer == -1.0f) {
        Prop *list[5];
        int n = propGroupList(prop->setup->unk04, list, 5);
        int i;

        for (i = 0; i < n; i++) {
            Prop *beam = list[i];

            if (beam->modelNum == 1248 || beam->modelNum == 1249)
                ((BeamState *)beam->data)->state = 3;
        }
        sub_9E720(prop, 0);
    }
    if (prop->timer > 0.0f) {
        Vec3 up, side, pos;

        prop->timer -= (1.0f / dword_4E8CEC) * dword_4E7944;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        side.x = cosineOf(prop->heading * 0.017453292f);
        side.y = 0.0f;
        side.z = sineOf(prop->heading * 0.017453292f);
        pos.x = prop->centre.x + prop->pos.x;
        pos.y = prop->centre.y + prop->pos.y;
        pos.z = prop->centre.z + prop->pos.z;
        pos.x += spread(&prop->unk1C0, &up) * up.x;
        pos.y += spread(&prop->unk1C0, &up) * up.y;
        pos.z += spread(&prop->unk1C0, &up) * up.z;
        pos.x += spread(&prop->unk1C0, &side) * side.x;
        pos.y += spread(&prop->unk1C0, &side) * side.y;
        pos.z += spread(&prop->unk1C0, &side) * side.z;
        sub_12B840((Vec3 *)&prop->unk0B4, &pos, (1.0f / dword_4E8CEC) * 4.0f);
        casingSetScale(0.3f);
    }
}

/* does a character stand near the line in front of a prop? */
static __forceinline int chrNearLine(Prop *prop)
{
    int i;

    if (dword_74C37C - g_numPlayers > 0) {
        float angle = prop->heading * 0.017453292f;
        float z = (float)cos(angle) * 8.0f + prop->pos.z - prop->pos.z;
        float x = -((float)sin(angle) * 8.0f + prop->pos.x - prop->pos.x);
        float length = (float)sqrt(SQ(x) + SQ(z));

        if (length > 0.0f) {
            float inv = 1.0f / length;

            z = inv * z;
            x = inv * x;
        }
        for (i = g_numPlayers; i < dword_74C37C; i++) {
            Prop *other = dword_7A3580[i]->prop;
            float dz = prop->pos.z - other->pos.z;
            float dx = prop->pos.x - other->pos.x;

            if (SQ(dx) + SQ(dz) > 36.0f)
                continue;
            if (absf(dx * z + dz * x) > 2.0f)
                continue;
            return 1;
        }
    }
    return 0;
}

/* a beam: it goes off when a character stands near its line, and sets off the alarm when it hits a player.
   NONMATCHING: the original keeps 36.0 in a register during the loop over the characters, and so has to load 1.0 again behind it:
   33 of 275 instructions, 4 without registers and stack slots. SQ at the distance is a guess; with the squares written out 37 and 8 differ.
   Differential test INCOMPLETE with seeds 1, 77 and 5303: nothing different, 52% of the code ran at most; 300 made-up valid records the same, 99% of the code */
void sub_209680(Prop *prop)
{
    BeamState *beam = prop->data;
    Vec3 dir, middle;
    float volume;

    dir.x = 0.0f;
    dir.y = 0.0f;
    dir.z = 10.0f;
    volume = -1.0f;
    if (beam->wait > 0.0f) {
        beam->wait -= (1.0f / dword_4E8CEC) * dword_4E794C;
        if (beam->wait < 0.0f)
            beam->wait = 0.0f;
    }
    if (chrNearLine(prop)) {
        beam->wait = 1.0f;
    } else if (beam->wait <= 0.0f) {
        if (beam->state == 1 || beam->state == 2) {
            beam->flicker -= (1.0f / dword_4E8CEC) * dword_4E794C;
            if (beam->flicker < 0.0f) {
                beam->flicker = 0.05f;
                beam->state = beam->state == 1 ? 2 : 1;
            }
            beam->time += (1.0f / dword_4E8CEC) * dword_4E794C;
            if (beam->time > 1.0f)
                beam->state = 3;
            prop->flags018 |= 0x40;
        }
        if (beam->state != 3 && beam->state != 2) {
            Vec3 from, to;
            Prop *hit;

            from.x = prop->centre.x + prop->pos.x;
            from.y = prop->centre.y + prop->pos.y;
            from.z = prop->centre.z + prop->pos.z;
            matRotateVec(prop->matrix, &dir);
            hit = sub_88C60(prop->roomNum, &from, &dir, 0, &to, 0, 0, 0x2000070, 0, 0);
            if (hit) {
                if (hit->kind == 8 && hit->chr && hit->chr->index < g_numPlayers) {
                    sub_209270(prop);
                } else if (hit->modelNum == prop->modelNum) {
                    sub_A5CE0(hit, 3, 0);
                    sub_A5CE0(hit, 10, 0);
                }
            }
            middle.x = to.x + from.x;
            middle.y = to.y + from.y;
            middle.z = to.z + from.z;
            middle.x *= 0.5f;
            middle.y *= 0.5f;
            middle.z *= 0.5f;
            volume = 1.0f;
            prop->unk0D0 = ((float)sqrt(SQ(to.x - from.x) + SQ(to.y - from.y) + SQ(to.z - from.z)));
        }
    }
    if (!(g_gameFlags & 0x20000000)) {
        if (approachValue(&beam->pitch, beam->pitchTo, 0.01f))
            beam->pitchTo = (RANDOM - 0.5f) * 0.1f;
        if (sub_468A0(&prop->sound22C, &middle, 862, volume, 10.0f, beam->pitch + 1.0f, 1))
            prop->flags018 |= 0x40;
    }
}

/* a beam in the direction the prop points */
void sub_209AC0(Prop *prop)
{
    float *data = prop->data;
    Vec3 to, from;

    to.x = 0.0f;
    to.y = 0.0f;
    to.z = 1.0f;
    if (!(data[0] > 0.0f) && S32(data, 4) != 3 && S32(data, 4) != 2) {
        float length;

        from.x = prop->centre.x + prop->pos.x;
        from.y = prop->centre.y + prop->pos.y;
        from.z = prop->centre.z + prop->pos.z;
        matRotateVec(prop->matrix, &to);
        length = prop->unk0D0;
        to.x *= length;
        to.y *= length;
        to.z *= length;
        to.x = from.x + to.x;
        to.y = from.y + to.y;
        to.z = from.z + to.z;
        sub_1ED60(1);
        sub_1C6F0((Mtx *)dword_7B0CC0->mtx208);
        sub_19D70(2);
        sub_19650(2);
        sub_1FF580(&from, &to, 0.04f, 0x7F00003F, texGetId(830));
    }
}

/* turn, then ten puffs around the rim and an explosion */
void sub_209C00(Prop *prop)
{
    if (prop->state) {
        if (prop->unk0D0 > 275.0f) {
            Vec3 pos;

            pos.x = 39.51f;
            pos.y = 5.86f;
            pos.z = 48.16f;
            prop->timer -= dword_4E794C * (1.0f / dword_4E8CEC);
            if (prop->timer < 0.0f) {
                Vec3 dir;
                float angle = prop->state * 0.62831855f;

                dir.x = 0.0f;
                dir.y = cosineOf(angle);
                dir.z = sineOf(angle);
                pos.x = 39.51f;
                pos.y = dir.y * 0.4f + 5.86f;
                pos.z = dir.z * 0.4f + 48.16f;
                prop->timer = 0.2f;
                sub_111AE0(0, &dword_75C090->particles[2], 1, &pos, &dir);
                sub_111AE0(0, &dword_75C090->particles[1], 1, &pos, &dir);
                lastEmitterSetLength((10 - prop->state) * 0.2f + 0.5f);
                prop->state++;
            }
            if (prop->state >= 10) {
                Vec3 dir;

                dir.x = 0.0f;
                dir.y = 1.0f;
                dir.z = 0.0f;
                sub_EFBD0(42, 4, &pos, &dir, 0, 0, 0.0f, 1);
                prop->state = 0;
            }
        } else {
            prop->unk0D0 += dword_4E794C * (1.0f / dword_4E8CEC) * 360.0f;
        }
    }
}

/* draw the picture of one of two cameras each tick and show both on the prop */
void sub_209E80(Prop *prop)
{
    int visible = prop->room & 0x80000000;
    ObjPartTex *tex = objMakePartTex(prop->obj);

    if (dword_75C084 != dword_7DE318) {
        int i;

        dword_75C084 = dword_7DE318;
        for (i = 0; i < g_numPlayers; i++) {
            if (g_players[i].state == 0x2000)
                visible = 0;
        }
        if (visible) {
            sub_C9B60(dword_75C088[dword_75C090->screen]);
            dword_4DCB10[2].flags |= 0xA00;
            sub_CC170(&dword_4DCB10[2], dword_4E794C * (1.0f / dword_4E8CEC), propFindByName('RF01' + dword_75C090->screen));
            sub_C9C00(sub_209E40);
            dword_75C090->screen = (dword_75C090->screen + 1) % 2;
        } else {
            sub_370E90();
            sub_C9B60(sub_C9B50());
        }
        tex[6].a = dword_75C088[0];
        tex[7].a = dword_75C088[1];
        sub_3708F0(prop, 0);
    }
}

void sub_209FD0(void)
{
    Vec3 pos, rot;
    Prop *prop;

    pos.x = 12.5f;
    pos.y = 3.0f;
    pos.z = 0.79999995f;
    prop = propCreate(1271, &pos, &rot, 0, 0);
    prop->pos.y = 3.3f - prop->centre.y + prop->unk1C0.y;
    pos.z -= 7.2f;
    prop = propCreate(1271, &pos, &rot, 0, 0);
    prop->pos.y = 3.3f - prop->centre.y + prop->unk1C0.y;
    pos.z = 9.22f;
    prop = propCreate(1271, &pos, &rot, 0, 0);
    prop->pos.y = 3.3f - prop->centre.y + prop->unk1C0.y;
    prop->roomNum = 213;
}

void sub_20A0D0(Prop *prop)
{
    approachValue(&prop->unk0D0, 1.0f, 0.1f);
    if (sub_468A0(&prop->sound22C, &prop->pos, 3068, prop->unk0D0, 10.0f, 1.0f, 0))
        prop->flags018 |= 0x40;
}

/* sink to the surface, then bubble */
void sub_20A120(Prop *prop)
{
    prop->pos.y -= dword_4E794C * (1.0f / dword_4E8CEC) * 0.1f;
    if (prop->centre.y + prop->unk1C0.y + prop->pos.y < 3.3f) {
        Vec3 dir, pos;

        dir.x = 0.0f;
        dir.y = -1.0f;
        dir.z = 0.0f;
        pos.x = prop->centre.x + prop->pos.x;
        pos.y = prop->centre.y + prop->pos.y;
        pos.z = prop->centre.z + prop->pos.z;
        prop->pos.y = 3.3f - prop->centre.y - prop->unk1C0.y;
        sub_111AE0(0, &dword_75C090->particles[0], 0, &pos, &dir);
        sub_A5CE0(prop, 3, sub_20A0D0);
        prop->unk0D0 = 0.0f;
    }
}

typedef struct TrailPoint { Vec3 pos, vel; } TrailPoint;

/* follow the last twenty points of the prop that owns the emitter */
void sub_20A230(Emitter *emitter, Vec3 *pos)
{
    Prop *prop = emitter->owner;
    TrailPoint *trail = prop->data;

    if (prop->flags & 0x80000000 || prop->timer < 0.0f) {
        emitter->unk74 = 0.0f;
        emitter->flags |= 0x800001;
        emitter->unk68 = 0.0f;
    } else {
        if (emitter->unk74 > prop->timer * 2.0f)
            emitter->unk74 = prop->timer * 2.0f;
        if (emitter->unk68 > prop->timer * 2.0f)
            emitter->unk68 = prop->timer * 2.0f;
    }
    prop->state++;
    pos->x = trail[prop->state % 20].pos.x;
    pos->y = trail[prop->state % 20].pos.y;
    pos->z = trail[prop->state % 20].pos.z;
    if (sub_378510(emitter))
        pos->y = 0.0f;
}

/* it breaks: a trail of twenty points starts from it, and the next stage of the fight */
void sub_20A310(Damage *hit)
{
    hit->target->health -= hit->amount;
    if (hit->target->health <= 0.0f) {
        TrailPoint *trail = hit->target->data;
        float m[16];
        Vec3 pos, dir;
        int i, callback;

        pos.x = 0.0f;
        pos.y = 1.0f;
        pos.z = 0.0f;
        sub_A14B0((Mtx *)m, hit->target, 0, 0);
        matRotateVec(m, &pos);
        dir.x = pos.x;
        dir.y = pos.y;
        dir.z = pos.z;
        pos.x = hit->target->pos.x + pos.x;
        pos.y = hit->target->pos.y + pos.y;
        pos.z = hit->target->pos.z + pos.z;
        for (i = 0; i < 20; i++) {
            Vec3 *vel = &trail[i].vel;

            vel->x = (syncRand() * (1.0f / 4294967296.0f) - 0.5f) * 2.0f;
            vel->y = (syncRand() * (1.0f / 4294967296.0f) - 0.5f) * 2.0f;
            vel->z = (syncRand() * (1.0f / 4294967296.0f) - 0.5f) * 2.0f;
            vel->y = (syncRand() * (1.0f / 4294967296.0f) + 0.5f) * 3.0f;
            matRotateVec(m, vel);
            trail[i].pos.x = pos.x;
            trail[i].pos.y = pos.y;
            trail[i].pos.z = pos.z;
        }
        callback = sub_378400((void (*)(void))sub_20A230, 1);
        sub_378530(0, 3, &pos, &dir, 0, 4096, callback, 10.0f, 0.6f, 0.5f, hit->target);
        hit->target->obj->shownParts &= ~1;
        hit->target->obj->shownParts |= 8;
        sub_16F470(hit->target, 4, 2, 0, 0, &dir, 600.0f);
        sub_9E720(hit->target, 0);
        if (!dword_78DB94) {
            sub_209FD0();
            sub_160F00(64);
            dword_78DB94 = 1;
        }
    }
}

static __inline float clamp01(float x)
{
    return MAX(0.0f, MIN(1.0f, x));
}

/* the fountain of twenty points that starts when it broke (sub_20A310), and its sound */
void sub_20A570(Prop *prop)
{
    if (prop->health <= 0.0f) {
        TrailPoint *trail = prop->data;
        float m[16];
        Vec3 pos;
        int i, first;

        pos.x = 0.0f;
        pos.y = 1.0f;
        pos.z = 0.0f;
        if (trail[0].pos.x == 3.4028235e38f)
            first = 1;
        else
            first = 0;
        sub_A14B0((Mtx *)m, prop, 0, 0);
        matRotateVec(m, &pos);
        pos.x = prop->pos.x + pos.x;
        pos.y = prop->pos.y + pos.y;
        pos.z = prop->pos.z + pos.z;
        for (i = 0; i < 20; i++) {
            if (trail[i].pos.y < 0.0f || first) {
                trail[i].vel.y = absf(trail[i].vel.y) * 0.5f;
                trail[i].pos.y = 0.0f;
                if (trail[i].vel.y < 2.0f || first) {
                    trail[i].vel.x = (syncRand() * (1.0f / 4294967296.0f) - 0.5f) * 2.0f;
                    trail[i].vel.y = (syncRand() * (1.0f / 4294967296.0f) - 0.5f) * 2.0f;
                    trail[i].vel.z = (syncRand() * (1.0f / 4294967296.0f) - 0.5f) * 2.0f;
                    trail[i].vel.y = (syncRand() * (1.0f / 4294967296.0f) + 0.5f) * 3.0f;
                    matRotateVec(m, &trail[i].vel);
                    trail[i].pos.x = pos.x;
                    trail[i].pos.y = pos.y;
                    trail[i].pos.z = pos.z;
                }
            }
            trail[i].vel.y -= (1.0f / dword_4E8CEC) * dword_4E794C * 9.8f;
            trail[i].pos.x += ((1.0f / dword_4E8CEC) * dword_4E794C) * trail[i].vel.x;
            trail[i].pos.y += ((1.0f / dword_4E8CEC) * dword_4E794C) * trail[i].vel.y;
            trail[i].pos.z += ((1.0f / dword_4E8CEC) * dword_4E794C) * trail[i].vel.z;
        }
        prop->timer -= (1.0f / dword_4E8CEC) * dword_4E794C;
        if (sub_468A0(&prop->sound22C, sub_A5A60(prop), 3067, clamp01(prop->timer), 10.0f, 1.0f, 0))
            prop->flags018 |= 0x40;
    }
}

void sub_20A8A0(Damage *hit)
{
    Prop *prop = hit->target;
    float mass = 3.4028235e38f;

    if ((!prop->setup || prop->setup->unk04 != 'NODM') && prop->modelNum != 1287) {
        if (prop->body)
            mass = sub_168040(prop->body);
        if (hit->unk24 != 23 || mass < 0.2f) {
            prop->health -= hit->amount;
            if (prop->health < 0.0f && prop->timer == 3.4028235e38f) {
                prop->obj->shownParts = 4;
                prop->timer = syncRand() * (1.0f / 4294967296.0f) + 10.0f;
                prop->state = 0;
                sub_A5CE0(prop, 3, sub_1F3F20);
                sub_167F90(prop);
                if (!prop->body) {
                    prop->body = sub_16C170(prop, 1);
                    if (prop->body)
                        sub_172760(prop->body, prop, 1, -1, 0);
                }
                if (prop->body)
                    sub_165D50(prop->body, (BodyCallback)sub_1EBED0, (ContactCallback)sub_1EBDC0);
            }
            if (prop->body)
                sub_1711D0(hit, 0);
        }
    }
}

/* a mine on the wall: its lamp blinks, and when the time is up it breaks open */
void sub_20AA40(Prop *prop)
{
    ObjPartTex *tex = objMakePartTex(prop->obj);

    if (dword_7DE318 != dword_75C090->ticked)
        dword_75C090->ticked = dword_7DE318;
    tex[2].a = dword_75C090->texture;
    if (!prop->unk1D4)
        prop->unk0C0 = MAX(prop->unk0C0 - (1.0f / dword_4E8CEC) * dword_4E794C * 45.0f, 0.0f);
    else
        prop->unk0C0 = MIN(prop->unk0C0 + (1.0f / dword_4E8CEC) * dword_4E794C * 45.0f, 90.0f);
    if (sub_160E80(64) && prop->setup && prop->setup->unk04 == 'MONI') {
        prop->unk0D0 -= (1.0f / dword_4E8CEC) * dword_4E794C;
        prop->obj->shownParts = dword_7DE318 / (dword_4E8CEC / 2) % 2 ? 2 : 0;
        prop->unk1D4 = 0;
        if (prop->unk0D0 < 0.0f) {
            Vec3 pos, normal, dir;
            Damage hit;

            memset(&hit, 0, sizeof(hit));
            normal.x = 0.0f;
            normal.y = -1.0f;
            normal.z = 0.0f;
            dir.x = 0.0f;
            dir.y = 1.0f;
            dir.z = 0.0f;
            hit.target = prop;
            hit.unk24 = 2;
            hit.amount = (RANDOM + 1.0f) * 0.2f;
            pos.x = (RANDOM - 0.5f) * 2.0f;
            pos.y = (RANDOM - 0.5f) * 2.0f;
            pos.z = (RANDOM - 0.5f) * 2.0f;
            hit.position = &pos;
            pos.x *= 0.05f;
            pos.y *= 0.05f;
            pos.z *= 0.05f;
            pos.x = prop->pos.x + pos.x;
            pos.y = prop->pos.y + pos.y;
            pos.z = prop->pos.z + pos.z;
            hit.unk2C = &normal;
            hit.direction = &dir;
            sub_BB6C0(&hit);
        }
    } else {
        prop->obj->shownParts = 1;
    }
}

/* draw a running bar pattern into the render target, once a tick.
   One x for the edge of the bar and the place of the stripe: nothing in the original shows it but the order of one sum, step + x (0x20AE92) */
void sub_20AD30(Prop *prop)
{
    if (dword_7DE318 != dword_75C090->drawn) {
        if (prop->unk0C0 == 0.0f && (prop->modelNum == 1286 || prop->modelNum == 1287)) {
            int y = 1;
            int n = (int)(sub_153890() * (1.0f / dword_4E8CEC) * 20.0f);

            sub_1ED60(2);
            sub_19D70(1);
            sub_1EFB0(0, 0, 64, 64, 127);
            sub_1ED60(1);
            sub_1ED50(texGetId(822));
            do {
                int x = dword_5051D8[n % 5];                    /* right edge of a bar, or the place of a stripe */
                int column = n % 40;
                int kind = n / 40 % 4;
                int v = n * 16 + 8;

                if (kind == 0) {
                    if (column > 1)
                        sub_1F090(0, y, x, y + 2, 0, v, x * 16, v, 0x7F7F7F);
                } else if ((kind == 1 || kind == 3) && column > 1) {
                    int step = 5;
                    if (kind == 3)
                        step = 2;
                    for (x = step; x < 64; x += step * 2)
                        sub_1F090(x, y, x + step, y + 2, x * 16, v, (x + step) * 16, v, 0x7F1F7F);
                } else if (kind == 2 && n % 2) {
                    x = column / 2 * 64 / 20;
                    sub_1F090(0, y, x, y + 2, 0, v, x * 16, v, 0x7F00007F);
                }
                y = (int)(y + 3.0f);
                n++;
            } while (y < 64);
        }
        dword_75C090->drawn = dword_7DE318;
        sub_18950(dword_75C090->texture);
    }
}

/* keep the emitter at its attachment point */
void sub_20AF60(Prop *prop)
{
    Vec3 pos, dir;
    Vec3 *point;

    dir.x = 0.0f;
    dir.y = -1.0f;
    dir.z = 0.0f;
    point = partPoints(prop->obj->model, 1);
    pos.x = point->x;
    pos.y = point->y;
    pos.z = point->z;
    matRotateVec(bodyGet(prop->body), &pos);
    matRotateVec(bodyGet(prop->body), &dir);
    pos.x = prop->pos.x + pos.x;
    pos.y = prop->pos.y + pos.y;
    pos.z = prop->pos.z + pos.z;
    emitterSetPos(*(Emitter **)prop->data, &pos);
    emitterSetRot(*(Emitter **)prop->data, &dir);
    sub_10EB90(*(Emitter **)prop->data, MAX(0.5f - dir.y, 0.0f));
}

void sub_20B090(Prop *prop)
{
    Vec3 dir;

    dir.x = 0.0f;
    dir.y = -1.0f;
    dir.z = 0.0f;
    prop->data = heapAlloc(4, 1, (int *)&prop->data, 0);
    sub_111AE0((Emitter **)prop->data, &dword_75C090->particles[3], 0, &prop->pos, &dir);
    sub_10EAE0(6.0f, 3.0f);
    lastEmitterSetLength(15.0f);
    sub_A5CE0(prop, 3, sub_20AF60);
}

/* let a part break off the prop */
Prop *sub_20B130(Prop *prop, Vec3 *dir, Vec3 *pos, float speed)
{
    int part;
    Prop *piece;

    sub_A5CE0(prop, 7, 0);
    sub_A5CE0(prop, 0, 0);
    prop->body = sub_16C170(prop, 1);
    prop->obj->shownParts &= ~2;
    sub_172760(prop->body, prop, 14, -1, 256);
    part = U8(bodyGet(prop->body), 0x1CC);
    if (dir)
        piece = sub_16EAB0(prop, 2, part, 0, 0, dir, speed, 0, 0, 0);
    else
        piece = sub_16EAB0(prop, 2, part, 0, pos, 0, speed, 0, 0, 0);
    sub_9E720(prop, sub_20B120);
    return piece;
}

void sub_20B200(Damage *hit)
{
    RayHit ray;
    Prop *prop = hit->target;
    float speed = 0.0f;

    rayHitGet(&ray);
    if (ray.part == 2)
        speed = 0.001f;
    prop = sub_20B130(prop, hit->direction, hit->position, speed);
    sub_1711D0(hit, 0);
    sub_20B090(prop);
}

void sub_208990(void)
{
    sub_A5E40(1276);
    sub_A5E40(1271);
    sub_A5E40(1283);
    sub_A5E40(1238);
    sub_A5E40(1239);
    sub_45590(81);
    sub_45590(17);
    sub_45590(948);
    sub_45590(1609);
    sub_45590(1610);
    dword_75C090 = memAlloc(1408, 1);
}

/* start of the level: its state, the scenes, path nodes and effects */
void sub_208B70(void)
{
    int i;

    memset(dword_75C090, 0, sizeof(LevelState208));
    dword_75C090->soundA = -1;
    dword_75C090->soundB = -1;
    dword_75C090->soundC = -1;
    sub_616D0(0, dword_505100, 1);
    sub_616D0(1, dword_505118, 1);
    sub_61720(dword_505100, dword_505118);
    sub_371840(64, 64);
    g_pathNodes[sub_9CC40(1069)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1184)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1196)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1503)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1509)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1336)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1335)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1515)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1497)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1523)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1522)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1521)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1520)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1519)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1517)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1556)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1561)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1558)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1559)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1563)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1508)].flags |= 0x10000;
    sub_36CEA0(2);
    emitterDefInit(&dword_75C090->emitters[0], 0, 0, 19, 1.0f, 849, 0, 1.0f);
    sub_111680(0x404060FF, 0x606070FF, 0x101010FF, 0.8f, 0.0f, 0.0f, 0.2f);
    sub_111860(0.0f, 6.2831855f, 0.31415927f, 0.15707964f);
    sub_1117F0(0.01f, 0.01f, 1.0f, 0.5f, 1.0f, 1.5f);
    sub_111920(0.0f, 0.8f, 9.8f, 0.78f);
    particleDefInit(&dword_75C090->particles[0], (int)&dword_75C090->emitters[0], 0, 0x4200006, 3.0f, 0.12f, 0.3f);
    sub_111510(35.0f, 0.0f, 250.0f, 0.0f);
    emitterDefInit(&dword_75C090->emitters[1], 0, 1, 1, 0.2f, 809, 0, 1.0f);
    sub_111680(0x404040FF, 0x606060FF, 0x101010FF, 0.8f, 0.0f, 0.0f, 0.2f);
    sub_111860(0.0f, 6.2831855f, 0.31415927f, 0.15707964f);
    sub_1117F0(0.01f, 0.02f, 0.2f, 0.2f, 1.0f, 1.5f);
    sub_111920(0.001f, 0.8f, 0.8f, 0.78f);
    particleDefInit(&dword_75C090->particles[1], (int)&dword_75C090->emitters[1], 0, 0x200006, 4.0f, 2.0f, 0.01f);
    sub_111510(1.0f, 0.0f, 250.0f, 0.0f);
    emitterDefInit(&dword_75C090->emitters[2], 0, 0, 1, 0.3f, 817, 0, 1.0f);
    sub_111680(0x6F6F6FFF, 0x6F6F6FFF, 0x101010FF, 0.8f, 0.0f, 0.0f, 0.2f);
    sub_111860(0.0f, 6.2831855f, 0.31415927f, 0.15707964f);
    sub_1117F0(0.02f, 0.03f, 0.02f, 0.03f, 1.0f, 1.5f);
    sub_111920(0.001f, 0.8f, 4.8f, 0.78f);
    particleDefInit(&dword_75C090->particles[2], (int)&dword_75C090->emitters[2], 0, 0x800000, 5.0f, 1.0f, 0.04f);
    sub_111510(0.0f, 0.0f, 15.0f, 0.0f);
    dword_78DB94 = 0;
    sub_1F1040();
    emitterDefInit(&dword_75C090->emitters[3], 0, 0, 17, 0.5f, 849, 0, 1.0f);
    sub_111680(0x404060FF, 0x606070FF, 0x101010FF, 1.0f, 0.0f, 0.0f, 0.6f);
    sub_111860(180.0f, 360.0f, 0.1f, 0.1f);
    sub_111920(0.001f, 0.8f, 2.0f, 0.0f);
    sub_1117F0(0.016f, 0.005f, 0.024f, 0.005f, 1.0f, 0.05f);
    particleDefInit(&dword_75C090->particles[3], (int)&dword_75C090->emitters[3], 0, 0x801, 0.1f, 0.1f, 0.01f);
    sub_111510(1.0f, 0.0f, 100.0f, 0.0f);
    for (i = 0; i < 6; i++)
        dword_75C090->down[i] = 0;
    sub_227850(7, 0, 2, 2, 2);
}

static int sub_208A40(int node)
{
    switch (sub_9D4A0(pathGetNode(node))) {
    case 5: {
        int id = sub_9A4C0(node);
        if (id >= 1291 && (id <= 1294 || id == 1504))
            return 1;
    }
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 6:
    case 7:
    case 8:
    case 35:
        return 0;
    }
    return 1;
}

void sub_20B360(Prop *prop)
{
    if (prop->timer > 0.0f)
        prop->timer -= dword_4E794C * (1.0f / dword_4E8CEC);
}

void sub_20B480(void)
{
    Vec3 a, b;
    int all = 1;
    int i;
    float level, raised;

    a.x = 53.47f;
    a.y = 0.5f;
    a.z = 40.92f;
    b.x = 5.2f;
    b.y = -4.0f;
    b.z = -18.07f;
    for (i = 0; i < g_numPlayers && all; i++) {
        if (g_players[i].controller > -1) {
            Prop *prop = g_players[i].prop;
            all &= sub_208A40(prop->chr->node);
        }
    }
    if (all) {
        level = (1.0f / dword_4E8CEC) * (4.0f / 3.0f);
        level = 0.0f - level;
    } else {
        level = (1.0f / dword_4E8CEC) * (4.0f / 3.0f);
    }
    dword_75C090->level += level;
    raised = dword_75C090->level;
    dword_75C090->level = MAX(0.0f, MIN(1.0f, raised));
    sub_468A0(&dword_75C090->soundA, 0, 17, dword_75C090->level, 50.0f, 1.0f, 0);
    sub_468A0(&dword_75C090->soundB, &a, 857, 1.5f, 5.0f, 1.0f, 0);
    sub_468A0(&dword_75C090->soundC, &b, 857, 1.5f, 5.0f, 1.0f, 0);
}

/* a puff every three seconds */
void sub_20B270(Prop *prop)
{
    if (prop->timer <= 0.0f) {
        Vec3 pos, dir;

        pos.x = 0.05f;
        pos.y = 0.83f;
        pos.z = 0.1f;
        dir.x = 0.0f;
        dir.y = -1.0f;
        dir.z = 0.0f;
        matRotateVec(prop->matrix, &pos);
        pos.x = prop->pos.x + pos.x;
        pos.y = prop->pos.y + pos.y;
        pos.z = prop->pos.z + pos.z;
        sub_111AE0(0, &dword_75C090->particles[3], 0, &pos, &dir);
        prop->timer = 3.0f;
        lastEmitterSetLength(3.0f);
    }
}

void sub_20B3E0(Prop *prop)
{
    if (prop->name == 'GNS1') {
        sub_A5CE0(prop, 3, 0);
        return;
    }
    if (!approachValue(&prop->timer, 1.1f, dword_4E794C * (1.0f / dword_4E8CEC)))
        prop->flags018 |= 0x40;
    if (sub_468A0(&prop->sound22C, sub_A5A60(prop), 873, prop->timer, 30.0f, 1.0f, 0))
        prop->flags018 |= 0x40;
}

/* his health runs out by itself, by difficulty */
static void sub_208AF0(Chr *chr)
{
    Prop *prop = chr->prop;
    float rate = 1.0f;

    switch (byte_7DE457) {
    case 0:
        rate = 0.038f;
        break;
    case 1:
        rate = 0.045f;
        break;
    case 2:
        rate = 0.058f;
        break;
    }
    prop->health -= (1.0f / dword_4E8CEC) * dword_4E7944 * rate;
    if (prop->health < 0.0f)
        sub_BD090(prop);
}

static __inline int chrHasFlag(Chr *chr, __int64 mask)
{
    __int64 flags = byte_7DE455 == 10 ? chr->flags10 : chr->flags18;

    return (flags & mask) != 0;
}

/* shows the health of a character on the HUD of the player */
static __forceinline void targetSet(Chr *chr)
{
    if (dword_7B0C7C->target != chr->prop) {
        dword_7B0C7C->target = chr->prop;
        chr->prop->unk268 = messageAlloc();
        sub_12C830(chr->prop->unk268, chr->prop);
    }
}

/* the level, every tick */
void sub_20B630(void)
{
    int i;

    if (!sub_2273C0(9)) {
        for (i = 0; i < g_numPlayers; i++) {
            if (dword_7A3580[i]->unk54C[36] == 1)
                sub_2274C0(9, 0.0f);
        }
    }
    sub_20B480();
    if (byte_7DE455 != 10 || g_numPlayers <= 1) {
        if (sub_227400(4) && dword_7B0C7C) {
            Chr *chr = sub_277FE0();

            if (!sub_2273C0(4))
                targetSet(chr);
            else
                dword_7B0C7C->target = 0;
        } else if (sub_227400(2) && dword_7B0C7C) {
            Chr *chr = sub_277FE0();

            if (!sub_2273C0(10)) {
                targetSet(chr);
                sub_208AF0(chr);
            } else {
                dword_7B0C7C->target = 0;
            }
        }
    }
    sub_2085B0();
    for (i = 0; i < g_numPlayers; i++) {
        if (g_players[i].unkF54 == 37 || g_players[i].unkF54 == 38) {
            sub_208810();
            return;
        }
        if (g_players[i].unk1568 >= 9 && g_players[i].unk1568 <= 10) {
            Chr *chr = 0;
            Prop *door = sub_B2350('CDWD');
            int k;

            for (k = g_numPlayers; k < dword_74C37C; k++) {
                Chr *other = dword_7A3580[k];

                if (other && other->def && other->def->team == 'TPCB') {
                    chr = other;
                    break;
                }
            }
            if (sub_B0F60(door) && chr) {
                if (sub_9A4C0(chr->node) != 1353 || chrHasFlag(chr, 1)) {
                    propDataClearFlags(door, 0x4000);
                    sub_B2330(door);
                    propDataSetFlags(door, 2);
                }
            }
        }
    }
}

/* a shot at one of a group: the beams of the group (models 1248 and 1249, drawn by sub_209AC0) start to go out, sub_209680 */
void sub_20B8C0(Damage *hit)
{
    if (hit->unk14 == 47) {
        Prop *list[5];
        int n = propGroupList(hit->target->setup->unk04, list, 5);
        int i;

        for (i = 0; i < n; i++) {
            Prop *prop = list[i];
            if (prop->modelNum == 1248 || prop->modelNum == 1249) {
                char *data = prop->data;
                S32(data, 4) = 1;
                F32(data, 0xC) = 0.0f;
            }
        }
        soundPlayAt(863, &hit->target->pos);
        sub_9E720(hit->target, 0);
        hit->target->timer = (syncRand() * (1.0f / 4294967296.0f) + 1.0f) * 0.5f;
        if (hit->position) {
            hit->target->unk0B4 = hit->position->x;
            hit->target->unk0B8 = hit->position->y;
            hit->target->unk0BC = hit->position->z;
        } else {
            hit->target->unk0B4 = hit->target->centre.x + hit->target->pos.x;
            hit->target->unk0B8 = hit->target->centre.y + hit->target->pos.y;
            hit->target->unk0BC = hit->target->centre.z + hit->target->pos.z;
        }
        hit->target->health = 0.0f;
    }
}

void sub_20BB00(Prop *prop)
{
    if (!prop->state) {
        soundPlayAt(864, &prop->pos);
        prop->state = 1;
    }
}

void sub_20BB70(Prop *prop)
{
    Vec3 axis;

    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    sub_153240(prop->obj->mtx);
    sub_153240(prop->obj->mtx + 16);
    sub_1536E0(prop->obj->mtx + 2 * 16, DEG(prop->unk0D0), &axis, partPoints(prop->obj->model, 2));
    sub_1536E0(prop->obj->mtx + 3 * 16, 0.7853982f - DEG(prop->unk0D0) * 0.25f, &axis, partPoints(prop->obj->model, 3));
    prop->flags |= 0x200000;
}

/* throw out an empty case, model 1283 */
void sub_20BC60(Prop *prop)
{
    float m[16];
    Vec3 push, spin, pos, rot;
    SoundRequest sound;
    Prop *shell;
    float force;

    push.x = 0.0f;
    push.y = 80.0f;
    push.z = 80.0f;
    spin.x = -50.265484f;
    spin.y = 0.0f;
    spin.z = 0.0f;
    pos.x = partPoints(prop->obj->model, 0)->x;
    pos.y = partPoints(prop->obj->model, 0)->y;
    pos.z = partPoints(prop->obj->model, 0)->z;
    pos.z += 0.09f;
    pos.y -= 0.15f;
    sub_A14B0((Mtx *)m, prop, 1, 0);
    matRotateVec(m, &push);
    matTransformPoint(m, &pos);
    rot.x = prop->unk0C0;
    rot.y = prop->heading;
    rot.z = prop->unk0C8 + 90.0f;
    shell = propCreate(1283, &pos, &rot, 0, 0);
    shell->body = sub_16C170(shell, 2);
    if (!shell->body) {
        propFree(shell);
        return;
    }
    sub_172760(shell->body, shell, 1, -1, 0x180);
    sub_16B790(shell->body, 8, -15);
    spin.x += (RANDOM - 0.5f) * 25.132742f;
    spin.y += (RANDOM - 0.5f) * 3.1415927f;
    spin.z += (RANDOM - 0.5f) * 3.1415927f;
    if (dword_4E7944 > 0) {
        spin.x = (1.0f / dword_4E794C) * spin.x;
        spin.y = (1.0f / dword_4E794C) * spin.y;
        spin.z = (1.0f / dword_4E794C) * spin.z;
    }
    sub_167C00(shell->body, &spin.x);
    sub_167F90(shell);
    force = ((RANDOM - 0.5f) + 1.0f) * 2.0f;
    push.x *= force;
    push.y *= force;
    push.z *= force;
    push.x = (RANDOM - 0.5f) * 50.0f;
    sub_16C8F0(shell->body, &push);
    sub_AE240(shell, 5.0f, 6);
    sub_45390(&sound);
    sound.hasPos = 1;
    sound.id = 875;
    sound.pos.x = pos.x;
    sound.pos.y = pos.y;
    sound.pos.z = pos.z;
    sub_45820(&sound);
}

void sub_20BFE0(Prop *prop)
{
    if (prop->timer > 0.0f) {
        prop->timer -= dword_4E794C * (1.0f / dword_4E8CEC);
        if (prop->timer < 0.0f) {
            sub_20BC60(prop);
            if (--prop->state > 0)
                prop->timer += 0.1f;
        }
    }
}

/* a point of a part, by both numbers in one word */
static __inline Vec3 *modelPoint(ObjModel *model, int ref)
{
    return &((RoomMesh *)model + ((ref >> 16) - model->numParts))->points[ref & 0xFFFF].pos;
}

/* fires a projectile of type 4 from its two muzzles by turns, with a sound now and then */
void sub_20C060(Prop *prop)
{
    int refs[2];
    Vec3 spread, dir, pos;
    int side;

    sub_20B3E0(prop);
    side = prop->state & 1;
    refs[0] = 0;
    refs[1] = 1;
    spread.x = ((syncRand() * 2.3283064e-10f) - 0.5f) * 2.0f;
    spread.y = ((syncRand() * 2.3283064e-10f) - 0.5f) * 2.0f;
    spread.z = ((syncRand() * 2.3283064e-10f) - 0.5f) * 2.0f;
    spread.x *= 0.05f;
    spread.y *= 0.05f;
    spread.z *= 0.05f;
    dir.x = prop->obj->mtx[8];
    dir.y = prop->obj->mtx[9];
    dir.z = prop->obj->mtx[10];
    dir.x += spread.x;
    dir.y += spread.y;
    dir.z += spread.z;
    pos.x = modelPoint(prop->obj->model, refs[side])->x;
    pos.y = modelPoint(prop->obj->model, refs[side])->y;
    pos.z = modelPoint(prop->obj->model, refs[side])->z;
    matTransformPoint(prop->obj->mtx, &pos);
    if (syncRand() * 2.3283064e-10f < dword_4E794C * 0.2f) {
        SoundRequest sound;

        sub_46570(&prop->sound228, 2.0f, 0.4f, 0);
        sub_45390(&sound);
        sound.range = 20.0f;
        sound.volume = 1.1f;
        sound.hasPos = 1;
        sound.id = 874;
        sound.pos.x = pos.x;
        sound.pos.y = pos.y;
        sound.pos.z = pos.z;
        prop->sound228 = sub_45820(&sound);
    }
    sub_EA9C0(4, &pos, &dir, 4.0f, prop, 0, 6, 0, 67, 0, 2, 0.25f);
    prop->state++;
}

/* what the props of the level begin with */
void sub_20C300(Prop *prop, PropSetup *setup)
{
    switch (prop->modelNum) {
    case 1238:
        prop->flags |= 0x4000000;
        sub_A5CE0(prop, 3, sub_20C060);
        break;
    case 268:
    case 269:
        prop->flags = (prop->flags & ~0x8000) | 0x4000;
        break;
    case 1239:
        prop->flags |= 0x40020000;
        prop->roomNum = 213;
        sub_A5CE0(prop, 3, sub_20B3E0);
        break;
    case 1248:
    case 1249:
        sub_A5CE0(prop, 3, sub_209680);
        sub_A5CE0(prop, 10, sub_209AC0);
        prop->data = sub_A59F0((int)prop, (int)setup, 24);
        memset(prop->data, 0, 24);
        break;
    case 1250:
    case 1251:
        prop->flags |= 0x14;
        prop->timer = -1.0f;
        sub_A5CE0(prop, 3, sub_2092A0);
        sub_9E720(prop, sub_20B8C0);
        sub_A5CE0(prop, 0, sub_209640);
        sub_9E650(prop);
        break;
    case 1252:
        sub_370B20(prop, setup);
        sub_209E10();
        sub_A5CE0(prop, 8, sub_209E80);
        prop->maxHealth = prop->health = 20.0f;
        break;
    case 1253:
    case 1254:
        prop->obj->shownParts |= 1;
        break;
    case 1260:
        prop->timer = syncRand() * 2.3283064e-10f + 10.0f;
        prop->data = sub_A59F0((int)prop, (int)setup, 480);
        *(float *)prop->data = 3.4028235e38f;
        sub_A5CE0(prop, 3, sub_20A570);
        prop->maxHealth = prop->health = 2.0f;
        prop->flags |= 0x10;
        sub_9E720(prop, sub_20A310);
        break;
    case 1275:
        sub_370B20(prop, setup);
        sub_A5CE0(prop, 8, sub_209FC0);
        break;
    case 1265:
    case 1286:
        sub_A5CE0(prop, 0, sub_20AA00);
    case 1287:
        prop->unk1D4 = 1;
        prop->unk0C0 += 90.0f;
        prop->unk0D0 = (syncRand() * 2.3283064e-10f) * 6.0f + 0.5f;
        prop->timer = 3.4028235e38f;
        prop->maxHealth = prop->health = 0.001f;
        prop->flags |= 0x14;
        prop->flags09C |= 0x9000018;
        sub_9E720(prop, sub_20A8A0);
        prop->unk032 = 2;
        sub_A5CE0(prop, 3, sub_20AA40);
        sub_A5CE0(prop, 8, sub_20AD30);
        if (!dword_75C090->texture)
            sub_18680(64, 64, &dword_75C090->texture);
        prop->obj->shownParts = 1;
        break;
    case 1277:
        prop->state = 0;
        prop->timer = 0.0f;
        prop->flags |= 4;
        prop->useDistanceSq = 1.0f;
        prop->useCosine = 0.0f;
        prop->unk0D0 = 0.0f;
        sub_966E0(prop->obj, 1, 0.0f);
        sub_A5CE0(prop, 2, sub_20BB70);
        sub_A5CE0(prop, 0, sub_20BB00);
        sub_A5CE0(prop, 3, sub_209C00);
        break;
    case 1271:
        sub_A5CE0(prop, 3, sub_20A120);
        break;
    case 1278:
        prop->timer = 0.0f;
        prop->obj->shownParts = 3;
        prop->flags |= 0x14;
        sub_A5CE0(prop, 7, sub_20B1E0);
        sub_A5CE0(prop, 0, sub_20B270);
        sub_A5CE0(prop, 3, sub_20B360);
        sub_9E720(prop, sub_20B200);
        break;
    case 1292:
    case 1293:
    case 1294:
    case 1295:
        prop->roomNum = prop->rooms[0] = 213;
        prop->rooms[1] = 9;
        prop->numRooms = 2;
        prop->flags |= 0x40020020;
        break;
    case 1279:
        prop->flags |= 0x14;
        sub_9E720(prop, sub_20B3B0);
        sub_A5CE0(prop, 0, sub_20BFB0);
        sub_A5CE0(prop, 3, sub_20BFE0);
        prop->state = 50;
        break;
    }
}
