/* level scripts, 0x1FCE90 - 0x2004D2 and 0x203350 - 0x206090 */
#include <string.h>
#include <math.h>
#include "system.h"
#include "i.h"
#include "../g/scripts.h"
#include "game.h"

#include "draw.h"
#include "actors.h"
#include "effects.h"
#include "level.h"
#include "maths.h"
#include "sound.h"
#include "screen.h"
#include "cpu.h"
#include "model.h"
#include "rooms.h"
#include "physics.h"
#include "scenes.h"
#include "texture.h"
#include "curves.h"
#include "drawcalls.h"
#include "blast.h"
#include "chrcalls.h"
#include "menucalls.h"
#include "ballSpark.h"
#include "loadList.h"


/* what the level with these scripts keeps between ticks */
typedef struct LevelState203 {
    LoopSound loops[4];         /* 0x00 sub_1FD060 */
    Vec3  wobble;               /* 0x20 springs of the three sizes of the big machine, sub_203980 */
    Vec3  wobbleSpeed;          /* 0x2C */
    float turn;                 /* 0x38 its angle */
    float nextKick;             /* 0x3C seconds */
    int   step;                 /* 0x40 number in dword_503AF8, 7: done */
    float stepTime;             /* 0x44 0 to 4 */
    int   numGrown;             /* 0x48 into done and grown */
    int   numShown;             /* 0x4C into shown */
    int   done[4];              /* 0x50 */
    Prop *grown[4];             /* 0x60 */
    Prop *shown[2];             /* 0x70 */
    float yaw, pitch;           /* 0x78 of the mounted gun at the last tick */
    float yawVolume, pitchVolume; /* 0x80 */
    int   yawSound, pitchSound; /* 0x88 */
    int   unk90;                /* 0x90 */
    float unk94;                /* 0x94 seconds until the next emitter, sub_1FD1B0 */
    Vec3  unk98;                /* 0x98 where the next one goes, along z: sub_1FD350 */
    int   unkA4;                /* 0xA4 how many so far */
    ParticleDef particles;      /* 0xA8 */
    EmitterDef emitter;         /* 0x12C */
} LevelState203;
ASSERT_SIZE(LevelState203, 504);

typedef struct TargetTrack { Vec3 pos; float range; } TargetTrack;      /* a target moves along z */
typedef struct RoutePoint { int prop, point; } RoutePoint;  /* point of a prop as sub_877C0 wants them, the other way round */

/* one step of the growth of the machine, 40 bytes */
typedef struct GrowStep {
    Vec3  from, to;             /* 0x00 */
    float scale0, scale1;       /* 0x18 */
    int   nextPart;             /* 0x20 the next prop of LevelState203.grown is hidden(?) */
    int   nextShown;            /* 0x24 the same for shown, and the step takes half the time */
} GrowStep;
ASSERT_SIZE(GrowStep, 40);
extern GrowStep dword_503AF8[7];
extern Vec3 dword_503C10;

static LevelState203 *dword_75C03C;
static float dword_75C038;
static int   dword_75C034;      /* which of the two props HNA1 and HNA2 was there last */
extern int   dword_78DD0C;
extern CsPak dword_503900[3], dword_503948[3];
extern struct { float unk00; int unk04, unk08; } dword_78DD24[8];           /* who reads it is not known */
void sub_1FEB00(void);
void sub_18A990(void);
extern Vec3 dword_503C1C;
extern RoutePoint dword_503C2C[];
extern TargetTrack dword_503A60[6];
extern int   dword_503A54[3];

void sub_204540(Vec3 *a, Vec3 *b, float size, unsigned int colour, float);
void lastEmitterSetFlags2(int set, int clear);

extern int dword_503990[], dword_5039B8[], dword_5039D0[], dword_503A14[];     /* lists of rooms */
extern struct { float x, y; } dword_503A24[6];

/* id of a path node by its number, -1 if there is none */
static __forceinline int nodeId(int num)
{
    if (num >= 8000 && num < 8350)
        return g_pathPickupNodes[num - 8000].id;
    if (num >= 8350 && num < 8370)
        return g_pathTempNodes[num - 8350].id;
    if (num >= 0 && num < dword_7B6664)
        return g_pathNodes[num].id;
    return -1;
}


/* load what the level needs */
void sub_1FC790(void)
{
    sub_A5E40(1859);
    sub_A5E40(1185);
    sub_A5E40(1192);
    sub_A5E40(1191);
    sub_A5E40(1196);
    sub_A5E40(1193);
    sub_A5E40(1213);
    sub_A5E40(1216);
    sub_A5E40(1215);
    sub_A5E40(1214);
    sub_A5E40(1217);
    sub_A5E40(1219);
    sub_A5E40(1220);
    sub_A5E40(1190);
    sub_45590(1226);
    sub_45590(1256);
    sub_45590(1257);
    sub_45590(1255);
    sub_18A950();
    dword_75C03C = memAlloc(512, 1);
}

void sub_1FC870(void)
{
    sub_45590(1226);
}

/* start of the level: its state, the scenes, path nodes and one effect */
void sub_1FC880(void)
{
    LevelState203 *state = dword_75C03C;

    memset(state, 0, sizeof(LevelState203));
    state->yawSound = -1;
    state->pitchSound = -1;
    state->loops[0].volume = 0.0f;
    state->loops[0].handle = -1;
    state->loops[1].volume = 0.0f;
    state->loops[1].handle = -1;
    state->loops[2].volume = 0.0f;
    state->loops[2].handle = -1;
    state->loops[3].volume = 0.0f;
    state->loops[3].handle = -1;
    dword_75C038 = 0.0f;
    dword_78DD0C = 0;
    sub_616D0(0, dword_503900, 3);
    sub_616D0(1, dword_503948, 3);
    sub_61720(dword_503900, dword_503948);
    sub_18A990();
    dword_75C034 = 0;
    g_pathNodes[sub_9CC40(1565)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1637)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1638)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1639)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1636)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1635)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1564)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1563)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1634)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1633)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1714)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1713)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1715)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1716)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1737)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1738)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1739)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1740)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1814)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1815)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1805)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1821)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1816)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1823)].flags |= 0x10000;
    g_pathNodes[sub_9CC40(1779)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1780)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1777)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1778)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1772)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1771)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1769)].flags |= 0x20000;
    g_pathNodes[sub_9CC40(1770)].flags |= 0x20000;
    dword_75C03C->unk94 = 0.0f;
    dword_75C03C->unk98.x = 76.86f;
    dword_75C03C->unk98.y = 54.2f;
    dword_75C03C->unk98.z = -89.48f;
    emitterDefInit(&dword_75C03C->emitter, 0, 1, 1, 0.7f, 817, 0, 1.0f);
    sub_111680(0x5F4A3F00, 0x5F4A3F00, 0x1E0F0A00, 0.9f, 0.0f, 0.1f, 0.1f);
    sub_1117F0(0.02f, 0.0f, 0.0f, 0.0f, 1.0f, 0.5f);
    sub_111860(180.0f, 360.0f, 0.0f, 2.0f);
    sub_111920(0.4f, 0.0f, -9.8f, 0.0f);
    sub_111960(2.0f);
    particleDefInit(&dword_75C03C->particles, (int)&dword_75C03C->emitter, 0, 1, 2.0f, 0.3f, 0.1f);
    sub_111510(1.0f, 0.0f, 30.0f, 0.6f);
    sub_1114F0(5.0f, 0.0f);
}

/* when a player reaches one node, send the other player to another */
void sub_1FCE90(Action *action)
{
    int i;

    for (i = 0; i < g_numPlayers; i++) {
        Chr *chr = g_players[i].prop->chr;

        if (chr && !(chr->flags24 & 8) && nodeId(chr->node) == action->def->unk0C) {
            sub_DA280(g_players[1 - i].prop->chr, sub_9CC40(action->def->unk10), 1);
            g_players[0].unkFA0 = 0.0f;
            g_players[0].unkFA4 = 0.0f;
            g_players[0].unkFA8 = 0.0f;
            return;
        }
    }
}

/* fills a table of eight; the names are not known */
void sub_1FCFB0(void)
{
    dword_78DD24[0].unk00 = 1.0f;
    dword_78DD24[0].unk04 = 0;
    dword_78DD24[1].unk00 = 1.5f;
    dword_78DD24[1].unk04 = 1;
    dword_78DD24[2].unk00 = 1.2f;
    dword_78DD24[2].unk04 = 0;
    dword_78DD24[3].unk00 = 1.3f;
    dword_78DD24[3].unk04 = 1;
    dword_78DD24[4].unk00 = 1.7f;
    dword_78DD24[4].unk04 = 0;
    dword_78DD24[5].unk00 = 2.0f;
    dword_78DD24[5].unk04 = 1;
    dword_78DD24[6].unk00 = 1.0f;
    dword_78DD24[6].unk04 = 0;
    dword_78DD24[7].unk00 = 1.9f;
    dword_78DD24[7].unk04 = 1;
}

void sub_1FD060(void)
{
    sub_46F40(79, &dword_75C03C->loops[0], dword_503990, 0.0f);
    sub_46F40(76, &dword_75C03C->loops[1], dword_5039B8, 0.0f);
    sub_46F40(77, &dword_75C03C->loops[2], sub_2273C0(3) ? 0 : dword_5039D0, 0.0f);
    sub_46F40(78, &dword_75C03C->loops[3], dword_503A14, 0.0f);
}

/* a black sheet that gets darker */
void sub_1FD0E0(Prop *prop)
{
    Vec3 corner[4];
    int alpha = (int)((dword_75C03C->unkA4 * 0.02f) * 70.0f) << 24;

    corner[0].x = 136.18f;
    corner[0].y = 66.0f;
    corner[0].z = -48.0f;
    corner[1].x = 76.18f;
    corner[1].y = 66.0f;
    corner[1].z = -48.0f;
    corner[2].x = 136.18f;
    corner[2].y = 66.0f;
    corner[2].z = 292.0f;
    corner[3].x = 76.18f;
    corner[3].y = 66.0f;
    corner[3].z = 292.0f;
    sub_19D70(1);
    sub_1AC50(&corner[0], &corner[1], &corner[2], &corner[3], alpha, alpha, alpha, alpha);
}

/* clouds that come from the walls on both sides, at random places */
void sub_1FD1B0(void)
{
    float dt = 1.0f / dword_4E8CEC;

    dword_75C03C->unk94 -= dt * dword_4E794C;
    if (dword_75C03C->unk94 <= 0.0f) {
        Vec3 dir, pos;
        int side, i;

        dir.x = -5.0f;
        dir.y = 0.89f;
        dir.z = 0.0f;
        side = syncRand() & 1;
        i = syncRand() % 6;
        dword_75C03C->unk94 = (randf() + 0.5f) * 0.1f;
        if (side) {
            pos.x = dword_503A24[i].x;
        } else {
            pos.x = 217.6f - dword_503A24[i].x;
            dir.x = 0.0f - dir.x;
        }
        pos.y = dword_503A24[i].y;
        pos.z = randf() * 134.0f + 56.0f;
        dword_75C03C->unk94 = (randf() + 0.5f) * 0.1f;
        sub_111AE0(0, &unk_7B0A80, 0, &pos, &dir);
        lastEmitterSetFlags2(8, 0);
        sub_10EAE0(15.0f, 15.0f);
    }
}

/* the same, one after the other along z; ends with a view of it */
void sub_1FD350(void)
{
    float dt;
    Vec3 dir, pos;

    dir.x = -5.0f;
    dir.y = 0.89f;
    dir.z = 0.0f;
    dt = 1.0f / dword_4E8CEC;
    dword_75C03C->unk94 -= dt * dword_4E794C;
    if (dword_75C03C->unk94 <= 0.0f) {
        Prop *fog = propFindByName('FOG1');
        int side = syncRand() & 1;
        int i = syncRand() % 6;

        if (side) {
            pos.x = dword_503A24[i].x;
        } else {
            pos.x = 217.6f - dword_503A24[i].x;
            dir.x = 0.0f - dir.x;
        }
        pos.y = dword_503A24[i].y;
        pos.z = dword_75C03C->unk98.z;
        dword_75C03C->unk94 = (randf() + 0.5f) * 0.1f;
        sub_111AE0(0, &unk_7B0A80, 0, &pos, &dir);
        lastEmitterSetFlags2(8, 0);
        sub_10EAE0(15.0f, 15.0f);
        sub_A5CE0(fog, 10, sub_1FD0E0);
        dword_75C03C->unk98.z += 10.0f;
        dword_75C03C->unkA4++;
    }
    if (dword_75C03C->unkA4 == 25) {
        sub_CEED0(sub_C6100('CLMV'), 4.0f);
        sub_2274C0(9, 0.0f);
        dword_75C03C->unk90 = 0;
    }
}

/* hits of a player on part 1 or 2 of the prop add up to 7 */
void sub_1FE960(Damage *hit)
{
    Mover *data = hit->target->mover;
    RayHit ray;

    rayHitGet(&ray);
    if (hit->unk10 && hit->unk10->index < g_numPlayers && hit->unk14 == 26 && (ray.part == 1 || ray.part == 2)) {
        data->speed += hit->amount;
        if (data->speed > 7.0f)
            data->speed = 7.0f;
    }
}

/* start all props 'BDG1', 'BDG2'... or let go of 'BNH1', 'BNH2'...; named by the action */
void sub_1FE9E0(Action *action)
{
    Prop *bridge = propFindByName('BDG1');
    Prop *bench = propFindByName('BNH1');

    while (bridge && action->def->name == 'BRDG') {
        Mover *data = bridge->mover;

        data->state = 0;
        data->speed = 1.75f;
        bridge = propFindByName(bridge->name + 1);
    }
    while (bench && action->def->name == 'SENT') {
        Vec3 dir;
        Mover *data;

        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 1.0f;
        data = bench->mover;
        S32(data, 0x34) = 2;
        matRotateVec(bench->matrix, &dir);
        F32(data, 0x10) = dir.x * 12.0f;
        F32(data, 0x14) = dir.y * 12.0f;
        F32(data, 0x18) = dir.z * 12.0f;
        bench = propFindByName(bench->name + 1);
    }
}

#define SINE(x)   dword_7A38A0[(int)((x) * 325.94931f + 0.5f) & 0x7FF]
#define COSINE(x) dword_7A38A0[((int)((x) * 325.94931f + 0.5f) + 512) & 0x7FF]
#define SWAP_COLOUR(c) (((((c) << 16) | ((c) & 0xFF00)) << 8) | ((((c) >> 16) | ((c) & 0xFF0000)) >> 8))
#define PUT_FLOAT(v) { *g_vtxOut = (v); g_vtxOut++; }
#define PUT_INT(v)   { *(int *)g_vtxOut = (v); g_vtxOut++; }
#define RANDOM (syncRand() * 2.3283064e-10f)
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN3(a, b, c) ((a) < (b) ? MIN(a, c) : MIN(b, c))
#define MAX3(a, b, c) ((a) > (b) ? MAX(a, c) : MAX(b, c))
#define MIN4(a, b, c, d) MIN(MIN3(a, b, c), d)
#define MAX4(a, b, c, d) MAX(MAX3(a, b, c), d)

/* the quad p0 p1 p2 p3 as the outline of a wall, and what is around it */
static __forceinline void wallBounds(Wall *wall)
{
    wall->minX = MIN4(wall->points[0].pos.x, wall->points[1].pos.x, wall->points[2].pos.x, wall->points[3].pos.x);
    wall->maxX = MAX4(wall->points[0].pos.x, wall->points[1].pos.x, wall->points[2].pos.x, wall->points[3].pos.x);
    wall->minZ = MIN4(wall->points[0].pos.z, wall->points[1].pos.z, wall->points[2].pos.z, wall->points[3].pos.z);
    wall->maxZ = MAX4(wall->points[0].pos.z, wall->points[1].pos.z, wall->points[2].pos.z, wall->points[3].pos.z);
}

static __forceinline void wallSet(Wall *wall, float ax, float ay, float az, Vec3 *aSide, float bx, float by, float bz, Vec3 *bSide)
{
    WallPoint *last = &wall->points[wall->numPoints];

    last->pos.x = 0.0f;
    last->pos.y = 0.0f;
    last->pos.z = 0.0f;
    last->unk0C = 0.0f;
    last->unk10 = 0.0f;
    *(float *)&last->unk14 = 0.0f;
    wall->points[0].pos.x = ax + aSide->x;
    wall->points[0].pos.y = ay + aSide->y;
    wall->points[0].pos.z = az + aSide->z;
    wall->points[1].pos.x = bx + bSide->x;
    wall->points[1].pos.y = by + bSide->y;
    wall->points[1].pos.z = bz + bSide->z;
    wall->points[2].pos.x = bx - bSide->x;
    wall->points[2].pos.y = by - bSide->y;
    wall->points[2].pos.z = bz - bSide->z;
    wall->points[3].pos.x = ax - aSide->x;
    wall->points[3].pos.y = ay - aSide->y;
    wall->points[3].pos.z = az - aSide->z;
    wall->points[0].unk0C = 0.0f;
    wall->points[1].unk0C = 0.0f;
    wall->points[2].unk0C = 0.0f;
    wall->points[3].unk0C = 0.0f;
    wall->points[0].unk10 = 0.0f;
    wall->points[1].unk10 = 0.0f;
    wall->points[2].unk10 = 0.0f;
    wall->points[3].unk10 = 0.0f;
    wallBounds(wall);
}

/* the floors of the bridge of light: from the end reached so far to each of the props 'BDG1', 'BDG2'... and on to the next */
void sub_1FEB00(void)
{
    Vec3 end = { 203.48f, 69.88f, 80.92f };
    Vec3 endSide = { 0.0f, 0.0f, 2.875f };
    int number = 0, last = 0;
    Prop *prop = propFindByName('BDG1');

    if (prop) {
        int moving = prop->mover->state == 1;
        Vec3 *corner = &PART_POINTS(prop->obj->model, 0)[4];

        if (prop->mover->speed == 0.0f) {
            end.x = prop->pos.x;
            end.y = prop->pos.y;
            end.z = prop->pos.z;
        }
        do {
            Vec3 side = { 0.0f, 0.0f, 2.875f };
            Vec3 nextSide = { 0.0f, 0.0f, 2.875f };
            Mover *data = prop->mover;
            Prop *next;
            Vec3 at, nextAt, offset;
            float grown, volume;
            float m[16];

            if (moving)
                data->speed = 5.6f;
            next = propFindByName(++number + 'BDG1');
            sub_A14B0((Mtx *)m, prop, 0, 0);
            at.x = prop->pos.x;
            at.y = prop->pos.y;
            at.z = prop->pos.z;
            offset.x = corner->x;
            offset.y = corner->y;
            offset.z = 0.0f;
            matRotateVec(m, &offset);
            at.x += offset.x;
            at.y += offset.y;
            at.z += offset.z;
            side.z = corner->z;
            matRotateVec(m, &side);
            if (next) {
                Mover *nextData = next->mover;

                sub_A14B0((Mtx *)m, next, 0, 0);
                nextAt.x = next->pos.x;
                nextAt.y = next->pos.y;
                nextAt.z = next->pos.z;
                offset.x = corner->x;
                offset.y = corner->y;
                offset.z = 0.0f;
                matRotateVec(m, &offset);
                nextAt.x += offset.x;
                nextAt.y += offset.y;
                nextAt.z += offset.z;
                nextSide.z = corner->z;
                matRotateVec(m, &nextSide);
                grown = nextData->speed / 7.0f;
                grown *= 0.5f;
            } else {
                last = 1;
                nextAt.x = 251.0f;
                nextAt.y = 78.69f;
                nextAt.z = 81.02f;
                nextSide.x = 0.0f;
                nextSide.y = 0.0f;
                nextSide.z = 2.875f;
                grown = 1.0f;
            }
            if (moving)
                grown = 0.0f;
            wallSet(prop->unk1F0[prop->numUnk1F0 - 2], end.x, end.y, end.z, &endSide, at.x, at.y, at.z, &side);
            if (!last) {
                if (grown > 0.0f) {
                    nextAt.x += at.x;
                    nextAt.y += at.y;
                    nextAt.z += at.z;
                    nextAt.x *= 0.5f;
                    nextAt.y *= 0.5f;
                    nextAt.z *= 0.5f;
                    nextSide.x += side.x;
                    nextSide.y += side.y;
                    nextSide.z += side.z;
                    nextSide.x *= 0.5f;
                    nextSide.y *= 0.5f;
                    nextSide.z *= 0.5f;
                    end.x = nextAt.x;
                    end.y = nextAt.y;
                    end.z = nextAt.z;
                    endSide.x = nextSide.x;
                    endSide.y = nextSide.y;
                    endSide.z = nextSide.z;
                } else {
                    end.x = nextAt.x;
                    end.y = nextAt.y;
                    end.z = nextAt.z;
                    endSide.x = nextSide.x;
                    endSide.y = nextSide.y;
                    endSide.z = nextSide.z;
                    nextAt.x = at.x;
                    nextAt.y = at.y;
                    nextAt.z = at.z;
                    nextSide.x = side.x;
                    nextSide.y = side.y;
                    nextSide.z = side.z;
                }
            }
            wallSet(prop->unk1F0[prop->numUnk1F0 - 1], at.x, at.y, at.z, &side, nextAt.x, nextAt.y, nextAt.z, &nextSide);
            volume = data->speed / 7.0f;
            sub_468A0(&prop->sound22C, sub_A5A60(prop), 1247, volume * 2.0f, 30.0f, 1.0f, 0);
            prop = next;
        } while (prop);
    }
}

static __forceinline void putPoint(float x, float y, float z)
{
    Vec3 p;

    p.x = x;
    p.y = y;
    p.z = z;
    PUT_FLOAT(p.x);
    PUT_FLOAT(p.y);
    PUT_FLOAT(p.z);
}

#define PUT_VERTEX(x, y, z, colour, u, v) { putPoint(x, y, z); PUT_INT(SWAP_COLOUR(colour)) PUT_FLOAT(u) PUT_FLOAT(v) }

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

/* FORM UNCERTAIN: shown is that up has a value in front of dir; that the first product reads it is a guess (with 0.0f and 1.0f written there it gives the same bytes). A second vector for 0, 1, 0 does not match.
   a ray of light: four strips through its middle; only in level 5 turned to its direction */
void sub_1FF580(Vec3 *a, Vec3 *b, float width, unsigned int colour, int texture)
{
    float u = RANDOM;
    int i;

    for (i = 0; i < 4; i++) {
        Vec3 out;

        out.x = 0.0f;
        out.y = COSINE(((i * 0.25f) * 3.1415927f)) * width;
        out.z = SINE(((i * 0.25f) * 3.1415927f)) * width;
        if (dword_79094C == 5) {
            Vec3 dir, side, up, flat;

            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            dir.x = a->x - b->x;
            dir.y = a->y - b->y;
            dir.z = a->z - b->z;
            flat.y = out.y;
            flat.z = out.z;
            normalize(&dir);
            side.x = dir.y * up.z - dir.z * up.y;
            side.y = dir.z * up.x - dir.x * up.z;
            side.z = dir.x * up.y - dir.y * up.x;
            normalize(&side);
            up.x = side.z * dir.y - side.y * dir.z;
            up.y = side.x * dir.z - side.z * dir.x;
            up.z = side.y * dir.x - side.x * dir.y;
            out.x = up.x * flat.y;
            out.y = up.y * flat.y;
            out.z = up.z * flat.y;
            out.x += side.x * flat.z;
            out.y += side.y * flat.z;
            out.z += side.z * flat.z;
        }
        sub_1CD90(2, 146, 0, 4, texture);
        PUT_VERTEX(a->x + out.x, a->y + out.y, a->z + out.z, colour, u, 0.0f);
        PUT_VERTEX(b->x + out.x, b->y + out.y, b->z + out.z, colour, u + 1.0f, 0.0f);
        PUT_VERTEX(a->x - out.x, a->y - out.y, a->z - out.z, colour, u, 1.0f);
        PUT_VERTEX(b->x - out.x, b->y - out.y, b->z - out.z, colour, u + 1.0f, 1.0f);
        sub_1D380();
    }
}

/* how bright a piece of the bridge is: it flickers while it grows */
#define BRIDGE_LIGHT(grown) ((grown) > 0.5f ? 1.0f : (grown) <= 0.0f || (grown) >= 1.75f ? (grown) * 2.0f : flicker * 0.5f)
#define LIGHT_COLOUR(light, most) (((unsigned int)((light) * (most)) & 0xFF) | 0x7F7F7F00)

/* Draws the bridge of light: three layers from each of the props 'BDG1', 'BDG2'... to the next and a ray along both edges. The last piece ends at a fixed place */
void sub_1FFA70(void)
{
    Vec3 end = { 203.48f, 69.85f, 80.92f };
    Vec3 endSide = { 0.0f, 0.0f, 2.875f };
    int last = 0;
    float flicker = (float)(syncRand() & 1);
    Prop *prop = propFindByName('BDG1');
    int name;
    Vec3 *corner;

    if (!prop)
        return;
    corner = &PART_POINTS(prop->obj->model, 0)[4];
    if (prop->mover->state == 1)
        return;
    if (prop->mover->pos < 0.5f && (syncRand() & 1))
        return;
    sub_19D70(2);
    sub_19650(2);
    name = 'BDG1';
    while (prop || !last) {
        Vec3 at, offset, from, to;
        Vec3 side = { 0.0f, 0.0f, 2.5f };
        int texture = -1, pass;
        unsigned int edgeColour = 0, colour = 0;
        Vec3 rail = { -0.3f, 2.5f, 7.6f }, rail2 = { -0.3f, 2.5f, -7.6f };     /* turned, but not used */
        float grown, edgeLight;    /* of the edge at -side and of the one at +side: always the same */
        float m[16];

        if (prop) {
            sub_A14B0((Mtx *)m, prop, 0, 0);
            at.x = prop->pos.x;
            at.y = prop->pos.y;
            at.z = prop->pos.z;
            offset.x = corner->x;
            offset.y = corner->y;
            offset.z = 0.0f;
            matRotateVec(m, &offset);
            at.x += offset.x;
            at.y += offset.y;
            at.z += offset.z;
            side.z = corner->z;
            matRotateVec(m, &side);
            grown = prop->mover->speed / 7.0f;
            matRotateVec(m, &rail);
            matRotateVec(m, &rail2);
        } else {
            last = 1;
            at.x = 251.5f;
            at.y = 78.47f;
            at.z = 81.02f;
            side.x = 0.0f;
            side.y = 0.0f;
            side.z = 2.875f;
            grown = 1.0f;
        }
        if (grown > 0.5f)
            edgeLight = 1.0f;
        else if (grown <= 0.0f || grown >= 1.75f)
            edgeLight = grown * 2.0f;
        else
            edgeLight = flicker * 0.5f;
        if (grown > 0.5f)
            grown = 1.0f;
        else if (grown <= 0.0f || grown >= 1.75f)
            grown = grown * 2.0f;
        else
            grown = flicker * 0.5f;
        for (pass = 0; pass < 3; pass++) {
            float size = 1.0f, u = 0.0f, v = 0.0f, scroll;

            switch (pass) {
            case 0:
                texture = texGetId(822);
                edgeColour = LIGHT_COLOUR(edgeLight, 15.0f);
                colour = LIGHT_COLOUR(grown, 15.0f);
                u = RANDOM;
                size = 4.0f;
                break;
            case 1:
                edgeColour = LIGHT_COLOUR(edgeLight, 63.0f);
                colour = LIGHT_COLOUR(grown, 63.0f);
                texture = texGetId(0);
                break;
            case 2:
                scroll = sub_153890() * (1.0f / dword_4E8CEC) * 0.25f;
                edgeColour = LIGHT_COLOUR(edgeLight, 31.0f);
                colour = LIGHT_COLOUR(grown, 31.0f);
                texture = texGetId(830);
                v = -(scroll - (int)scroll);
                u = RANDOM;
                break;
            }
            at.x -= 0.2f;
            sub_1CD90(2, 146, 0, 4, texture);
            offset.x = end.x + endSide.x;
            offset.y = end.y + endSide.y;
            offset.z = end.z + endSide.z;
            PUT_FLOAT(offset.x);
            PUT_FLOAT(offset.y);
            PUT_FLOAT(offset.z);
            PUT_INT(SWAP_COLOUR(edgeColour));
            PUT_FLOAT(u);
            PUT_FLOAT(v);
            offset.x = at.x + side.x;
            offset.y = at.y + side.y;
            offset.z = at.z + side.z;
            PUT_FLOAT(offset.x);
            PUT_FLOAT(offset.y);
            PUT_FLOAT(offset.z);
            PUT_INT(SWAP_COLOUR(edgeColour));
            PUT_FLOAT(u);
            PUT_FLOAT(v + size);
            offset.x = end.x - endSide.x;
            offset.y = end.y - endSide.y;
            offset.z = end.z - endSide.z;
            PUT_FLOAT(offset.x);
            PUT_FLOAT(offset.y);
            PUT_FLOAT(offset.z);
            PUT_INT(SWAP_COLOUR(colour));
            PUT_FLOAT(u + size);
            PUT_FLOAT(v);
            offset.x = at.x - side.x;
            offset.y = at.y - side.y;
            offset.z = at.z - side.z;
            PUT_FLOAT(offset.x);
            PUT_FLOAT(offset.y);
            PUT_FLOAT(offset.z);
            PUT_INT(SWAP_COLOUR(colour));
            PUT_FLOAT(u + size);
            PUT_FLOAT(v + size);
            sub_1D380();
        }
        texture = texGetId(830);
        from.x = end.x + endSide.x;
        from.y = end.y + endSide.y;
        from.z = end.z + endSide.z;
        to.x = at.x + side.x;
        to.y = at.y + side.y;
        to.z = at.z + side.z;
        sub_1FF580(&from, &to, 0.4f, 0x7F7F7F3F, texture);
        from.x = end.x - endSide.x;
        from.y = end.y - endSide.y;
        from.z = end.z - endSide.z;
        to.x = at.x - side.x;
        to.y = at.y - side.y;
        to.z = at.z - side.z;
        sub_1FF580(&from, &to, 0.4f, 0x7F7F7F3F, texture);
        end.x = at.x;
        end.y = at.y;
        end.z = at.z;
        endSide.x = side.x;
        endSide.y = side.y;
        endSide.z = side.z;
        prop = propFindByName(++name);
    }
}

/* sounds and shaking of a gun that turns and fires */
void sub_203350(Prop *prop)
{
    if (dword_4E7944) {
        char *gun = prop->data;
        char *held = PTR(gun, 0x6C);
        float yaw = absf(dword_75C03C->yaw - F32(gun, 0x24));
        float pitch = absf(dword_75C03C->pitch - F32(gun, 0x1C));
        int i;

        if (yaw >= 360.0f)
            yaw -= 360.0f;
        dword_75C03C->yaw = F32(gun, 0x24);
        dword_75C03C->pitch = F32(gun, 0x1C);
        approachValue(&dword_75C03C->yawVolume, yaw / (dword_4E794C * (1.0f / dword_4E8CEC) * 50.0f), 0.1f);
        approachValue(&dword_75C03C->pitchVolume, pitch / (dword_4E794C * (1.0f / dword_4E8CEC) * 30.0f), 0.1f);
        sub_468A0(&dword_75C03C->yawSound, 0, 1260, dword_75C03C->yawVolume, 50.0f, dword_75C03C->yawVolume * 0.05f + 0.95f, 1);
        sub_468A0(&dword_75C03C->pitchSound, 0, 1259, dword_75C03C->pitchVolume, 50.0f, dword_75C03C->pitchVolume * 0.05f + 0.95f, 1);
        if (F32(held, 0x108) >= dword_75C038 && F32(held, 0x108) >= 0.01f) {
            if (prop->sound22C < 0)
                prop->sound22C = sub_21780(1261);
        } else {
            sub_46570(&prop->sound22C, 1.0f, 0.1f, 0);
        }
        if (F32(held, 0x108) > 0.05f) {
            for (i = 0; i < g_numPlayers; i++)
                playerAddShake(&g_players[i], 0.1f, F32(held, 0x108) * 2.0f, F32(held, 0x108) * 0.04f);
        }
        dword_75C038 = F32(held, 0x108);
    }
}

void sub_203930(Prop *prop)
{
    prop->timer += dword_4E7944 * (1.0f / dword_4E8CEC);
    if (prop->timer > 1.0f)
        prop->timer = 1.0f;
}

#define TICK_SECONDS ((1.0f / dword_4E8CEC) * dword_4E7944)

/* the machine grows step by step and wobbles like jelly */
void sub_203980(Prop *prop)
{
    int i;

    if (dword_75C03C->step < 7) {
        dword_75C03C->stepTime += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (dword_503AF8[dword_75C03C->step].nextShown || dword_75C03C->step == 0)
            dword_75C03C->stepTime += (1.0f / dword_4E8CEC) * dword_4E794C;
        if (dword_75C03C->stepTime > 4.0f) {
            dword_75C03C->done[dword_75C03C->numGrown] = 1;
            if (++dword_75C03C->step < 7) {
                dword_75C03C->stepTime = 0.0f;
                if (dword_503AF8[dword_75C03C->step].nextPart) {
                    dword_75C03C->numGrown++;
                    if (dword_75C03C->grown[dword_75C03C->numGrown])
                        dword_75C03C->grown[dword_75C03C->numGrown]->flags |= 1;
                }
                if (dword_503AF8[dword_75C03C->step].nextShown) {
                    if (dword_75C03C->shown[dword_75C03C->numShown])
                        dword_75C03C->shown[dword_75C03C->numShown]->flags |= 1;
                    dword_75C03C->numShown++;
                }
            }
        }
    }
    dword_75C03C->nextKick -= TICK_SECONDS;
    dword_75C03C->turn += TICK_SECONDS * 0.8f;
    if (dword_75C03C->nextKick < 0.0f) {
        int axis = syncRand() % 3;
        float kick = (syncRand() * 2.3283064e-10f) * -2.0f;

        (&dword_75C03C->wobbleSpeed.x)[axis] += kick;
        (&dword_75C03C->wobbleSpeed.x)[(axis + 1) % 3] -= kick * 0.5f;
        (&dword_75C03C->wobbleSpeed.x)[(axis + 2) % 3] -= kick * 0.5f;
        dword_75C03C->nextKick = ((syncRand() * 2.3283064e-10f) + 1.0f) * 1.125f;
    }
    for (i = 0; i < 4; i++) {
        dword_75C03C->wobbleSpeed.x = (TICK_SECONDS * -5.6f) * dword_75C03C->wobble.x + dword_75C03C->wobbleSpeed.x;
        dword_75C03C->wobbleSpeed.y = (TICK_SECONDS * -5.6f) * dword_75C03C->wobble.y + dword_75C03C->wobbleSpeed.y;
        dword_75C03C->wobbleSpeed.z = (TICK_SECONDS * -5.6f) * dword_75C03C->wobble.z + dword_75C03C->wobbleSpeed.z;
        dword_75C03C->wobble.x += TICK_SECONDS * dword_75C03C->wobbleSpeed.x;
        dword_75C03C->wobble.y += TICK_SECONDS * dword_75C03C->wobbleSpeed.y;
        dword_75C03C->wobble.z += TICK_SECONDS * dword_75C03C->wobbleSpeed.z;
        dword_75C03C->wobbleSpeed.x *= 0.978f;
        dword_75C03C->wobbleSpeed.y *= 0.978f;
        dword_75C03C->wobbleSpeed.z *= 0.978f;
    }
    if (dword_75C03C->done[2] && dword_75C03C->step == 5) {
        prop = propFindByName('INCC');
        if (prop)
            propFree(prop);
    }
}

/* places a part of the machine: some grow and move with the steps, a ring only grows, two parts face the camera */
void sub_204080(Prop *prop)
{
    float scaleM[16], m[16], turnM[16], centreM[16];
    int moves = 0, faces = 0, ring = 0;
    float angle = 0.0f;
    float t;
    int i;

    switch (prop->modelNum) {
    case 1196:
        if (!dword_75C03C->done[0])
            ring = 1;
        break;
    case 1193:
        if (!dword_75C03C->done[1])
            moves = 1;
        break;
    case 1194:
        if (dword_75C03C->done[3])
            break;
    case 1195:
        moves = 1;
        break;
    case 1198:
    case 1199:
        faces = 1;
        angle = (float)atan2((dword_7B0CC0->unk27C.x - prop->pos.x), (dword_7B0CC0->unk27C.z - prop->pos.z)) + 3.1415927f;
        break;
    }
    t = dword_75C03C->stepTime * 0.25f;
    if (faces || prop->modelNum == 1196)
        sub_153440(turnM, angle);
    else
        sub_153440(turnM, dword_75C03C->turn);
    sub_153550(centreM, 0.0f - prop->centre.x, 0.0f - prop->centre.y, 0.0f - prop->centre.z);
    if (moves) {
        unsigned int n = dword_75C03C->step;
        float scale = dword_503AF8[n].scale1 * t + dword_503AF8[n].scale0 * (1.0f - t);
        prop->pos.x = (dword_503AF8[dword_75C03C->step].from.x * (1.0f - t));
        prop->pos.y = dword_503AF8[dword_75C03C->step].from.y * (1.0f - t);
        prop->pos.z = dword_503AF8[dword_75C03C->step].from.z * (1.0f - t);
        prop->pos.x += dword_503AF8[dword_75C03C->step].to.x * t;
        prop->pos.y += dword_503AF8[dword_75C03C->step].to.y * t;
        prop->pos.z += dword_503AF8[dword_75C03C->step].to.z * t;
        prop->pos.x += dword_503C10.x;
        prop->pos.y += dword_503C10.y;
        prop->pos.z += dword_503C10.z;
        prop->pos.x -= prop->centre.x;
        prop->pos.y -= prop->centre.y;
        prop->pos.z -= prop->centre.z;
        sub_153600(scaleM, scale, scale, scale);
    } else if (ring) {
        float scale = (1.0f - t) * dword_503AF8[dword_75C03C->step].scale0 + t * dword_503AF8[dword_75C03C->step].scale1;
        sub_153600(scaleM, scale, scale, 1.0f);
    } else if (faces) {
        sub_153600(scaleM, prop->timer, prop->timer, prop->timer);
    } else {
        sub_153240(scaleM);
    }
    matScaleColumns(scaleM, dword_75C03C->wobble.x * 0.1f + 1.0f, dword_75C03C->wobble.y * 0.1f + 1.0f, dword_75C03C->wobble.z * 0.1f + 1.0f);
    matScaleColumns(scaleM, 0.7f, 0.7f, 0.7f);
    sub_153550(m, prop->centre.x, prop->centre.y, prop->centre.z);
    sub_153650(m, scaleM);
    sub_153650(m, turnM);
    sub_153650(m, centreM);
    for (i = 0; i < prop->obj->model->numMatrices; i++)
        sub_1531D0(prop->obj->mtx + i * 16, m);
    prop->flags |= 0x200000;
}

void sub_2044C0(Prop *prop)
{
    if (prop->state) {
        float size = prop->timer - dword_4E794C * (1.0f / dword_4E8CEC);
        prop->timer = size;
        if (size > 0.0f) {
            sub_153600((char *)prop + 0x274, size, size, 1.0f);
            prop->flags &= ~0x1000;
        } else {
            propFree(prop);
        }
    }
}


/* a beam from a to b, as two crossed strips. glow: only a, a glow of that width that is turned to the camera */
void sub_204540(Vec3 *a, Vec3 *b, float size, unsigned int colour, float glow)
{
    float u = 0.0f;
    int texture = texGetId(829);
    float v = 1.0f, length = 1.0f;
    Vec3 from, to, pos;

    to.x = b->x;
    to.y = b->y;
    to.z = b->z;
    from.x = a->x;
    from.y = a->y;
    from.z = a->z;
    if (glow != 0.0f) {
        int n = (int)((3.1415927f - (float)atan2(dword_7B0CC0->unk27C.x - from.x, dword_7B0CC0->unk27C.z - from.z)) * 325.94931f + 0.5f);
        Vec3 way;

        way.x = dword_7A38A0[(n + 512) & 0x7FF];
        way.y = 0.0f;
        way.z = dword_7A38A0[n & 0x7FF];
        to.x = (glow * 0.5f) * way.x + from.x;
        to.y = (glow * 0.5f) * way.y + from.y;
        to.z = (glow * 0.5f) * way.z + from.z;
        from.x = (glow * -0.5f) * way.x + from.x;
        from.y = (glow * -0.5f) * way.y + from.y;
        from.z = (glow * -0.5f) * way.z + from.z;
        texture = texGetId(822);
        v = 0.0f;
        length = glow * 4.0f;
        u = glow * glow;
    }
    sub_1CD90(2, 146, 0, 4, texture);
    pos.x = dword_7B0CC0->unk364.x * (size * 0.5f) + from.x;
    pos.y = dword_7B0CC0->unk364.y * (size * 0.5f) + from.y;
    pos.z = dword_7B0CC0->unk364.z * (size * 0.5f) + from.z;
    PUT_FLOAT(pos.x);
    PUT_FLOAT(pos.y);
    PUT_FLOAT(pos.z);
    PUT_INT(SWAP_COLOUR(colour));
    PUT_FLOAT(u);
    PUT_FLOAT(0.0f);
    pos.x = dword_7B0CC0->unk364.x * (0.0f - size) + pos.x;
    pos.y = dword_7B0CC0->unk364.y * (0.0f - size) + pos.y;
    pos.z = dword_7B0CC0->unk364.z * (0.0f - size) + pos.z;
    PUT_FLOAT(pos.x);
    PUT_FLOAT(pos.y);
    PUT_FLOAT(pos.z);
    PUT_INT(SWAP_COLOUR(colour));
    PUT_FLOAT(u);
    PUT_FLOAT(v);
    pos.x = dword_7B0CC0->unk364.x * (size * 0.5f) + to.x;
    pos.y = dword_7B0CC0->unk364.y * (size * 0.5f) + to.y;
    pos.z = dword_7B0CC0->unk364.z * (size * 0.5f) + to.z;
    PUT_FLOAT(pos.x);
    PUT_FLOAT(pos.y);
    PUT_FLOAT(pos.z);
    PUT_INT(SWAP_COLOUR(colour));
    PUT_FLOAT(length + u);
    PUT_FLOAT(0.0f);
    pos.x = dword_7B0CC0->unk364.x * (0.0f - size) + pos.x;
    pos.y = dword_7B0CC0->unk364.y * (0.0f - size) + pos.y;
    pos.z = dword_7B0CC0->unk364.z * (0.0f - size) + pos.z;
    PUT_FLOAT(pos.x);
    PUT_FLOAT(pos.y);
    PUT_FLOAT(pos.z);
    PUT_INT(SWAP_COLOUR(colour));
    PUT_FLOAT(length + u);
    PUT_FLOAT(v);
    sub_1D380();
    if (glow == 0.0f) {
        sub_1CD90(2, 146, 0, 4, texture);
        pos.x = dword_7B0CC0->unk370.x * (size * 0.5f) + from.x;
        pos.y = dword_7B0CC0->unk370.y * (size * 0.5f) + from.y;
        pos.z = dword_7B0CC0->unk370.z * (size * 0.5f) + from.z;
        PUT_FLOAT(pos.x);
        PUT_FLOAT(pos.y);
        PUT_FLOAT(pos.z);
        PUT_INT(SWAP_COLOUR(colour));
        PUT_FLOAT(u);
        PUT_FLOAT(0.0f);
        pos.x = dword_7B0CC0->unk370.x * (0.0f - size) + pos.x;
        pos.y = dword_7B0CC0->unk370.y * (0.0f - size) + pos.y;
        pos.z = dword_7B0CC0->unk370.z * (0.0f - size) + pos.z;
        PUT_FLOAT(pos.x);
        PUT_FLOAT(pos.y);
        PUT_FLOAT(pos.z);
        PUT_INT(SWAP_COLOUR(colour));
        PUT_FLOAT(u);
        PUT_FLOAT(v);
        pos.x = dword_7B0CC0->unk370.x * (size * 0.5f) + to.x;
        pos.y = dword_7B0CC0->unk370.y * (size * 0.5f) + to.y;
        pos.z = dword_7B0CC0->unk370.z * (size * 0.5f) + to.z;
        PUT_FLOAT(pos.x);
        PUT_FLOAT(pos.y);
        PUT_FLOAT(pos.z);
        PUT_INT(SWAP_COLOUR(colour));
        PUT_FLOAT(length + u);
        PUT_FLOAT(0.0f);
        pos.x = dword_7B0CC0->unk370.x * (0.0f - size) + pos.x;
        pos.y = dword_7B0CC0->unk370.y * (0.0f - size) + pos.y;
        pos.z = dword_7B0CC0->unk370.z * (0.0f - size) + pos.z;
        PUT_FLOAT(pos.x);
        PUT_FLOAT(pos.y);
        PUT_FLOAT(pos.z);
        PUT_INT(SWAP_COLOUR(colour));
        PUT_FLOAT(length + u);
        PUT_FLOAT(v);
        sub_1D380();
    }
}

/* ten flickering streaks below the prop */
void sub_204CD0(Prop *prop)
{
    if (prop->timer > 0.0f) {
        int filter = sub_19D70(2);
        int blend = sub_19650(2);
        float length = 0.9f;
        Vec3 pos;
        int i;

        vecCopy(&pos, &prop->pos);
        pos.y -= prop->unk1C0.y;
        for (i = 0; i < 10; i++) {
            sub_204540(&pos, &pos, 0.01f, (unsigned int)(prop->timer * 127.0f) & 0xFF | 0x7F7F4F00, length);
            pos.y -= 0.03f;
            if (length < 0.8f) {
                length += 0.5f;
                pos.y -= 0.03f;
            }
            length += 0.13f;
            if (length >= 1.05f)
                length -= 0.7f;
            else if (length > 1.0f)
                length -= 0.2f;
        }
        sub_19D70(filter);
        sub_19650(blend);
    }
}

#define SQ(x) ((x) * (x))
#define DISTANCE(a, b) ((float)sqrt(SQ((a).z - (b).z) + SQ((a).y - (b).y) + SQ((a).x - (b).x)))

#define SIGN(x) ((x) / absf(x))

/* a vector from its three parts */
static __inline void setVec(Vec3 *v, float x, float y, float z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

/* six glowing threads that hang from the machine, each with a bend; at first they grow. The first four end in a drop.
   NONMATCHING: both distances take y before z in ours; near z is worked out behind far z; registers at the head of the loop;
   the colour is set in the loop, the compiler lifts it out behind the start of i, as in the original; 4 bytes shorter. setVec and way are guesses: the products with
   the quotient and the stores of the points have the order of the original with them. Differential test INCOMPLETE with seeds 1, 77 and 5303: 0% of
   the code ran; on made-up valid records 500 runs the same, all of the code (evidence, not a verdict) */
void sub_204E20(Prop *prop)
{
    Vec3 points[6] = { { 0.0f, 1.5f, 1.0f }, { 0.0f, 1.4f, 0.1f }, { 0.0f, 1.3f, 1.4f }, { 0.0f, 1.2f, -0.5f }, { 0.0f, 1.1f, 1.8f }, { 0.0f, 0.9f, -1.5f } };
    Vec3 centre, from, mid, to;
    float part, reach;
    int filter, blend, i;
    unsigned int colour;

    if (dword_75C03C->step == 0)
        part = dword_75C03C->stepTime * 0.25f;
    else
        part = 1.0f;
    reach = part * 2.5f;
    filter = sub_19D70(2);
    blend = sub_19650(2);
    centre.x = prop->centre.x + prop->pos.x;
    centre.y = prop->centre.y + prop->pos.y;
    centre.z = prop->centre.z + prop->pos.z;
    for (i = 0; i < 6; i++) {
        float low = points[i].y - 1.0f;

        colour = (unsigned int)(part * 63.0f) & 0xFF | 0x7F7F4F00;
        setVec(&from, (-1.0f / (float)tan(76.6f * (3.1415927f / 180.0))) * low + centre.x, low + centre.y, points[i].z * 0.3f + centre.z);
        setVec(&to, from.x, centre.y + points[i].y, points[i].z + centre.z);
        setVec(&mid, from.x, to.y, (SIGN(points[i].z) * (points[i].y / SINE(70.0f * 0.017453292f))) * COSINE(70.0f * 0.017453292f) + from.z);
        if (part < 1.0f) {
            float length = DISTANCE(from, mid);

            if (reach >= length) {
                float length2 = DISTANCE(mid, to);

                sub_204540(&from, &mid, 0.06f, colour, 0.0f);
                if (length2 + length > reach) {
                    Vec3 way;
                    float k;

                    way.x = to.x - mid.x;
                    way.y = to.y - mid.y;
                    way.z = to.z - mid.z;
                    k = reach / (length2 + length);
                    to.x = k * way.x + mid.x;
                    to.y = k * way.y + mid.y;
                    to.z = k * way.z + mid.z;
                }
                sub_204540(&mid, &to, 0.06f, colour, 0.0f);
            } else {
                Vec3 way;
                float k;

                way.x = mid.x - from.x;
                way.y = mid.y - from.y;
                way.z = mid.z - from.z;
                k = reach / length;
                mid.x = k * way.x + from.x;
                mid.y = k * way.y + from.y;
                mid.z = k * way.z + from.z;
                sub_204540(&from, &mid, 0.06f, colour, 0.0f);
            }
        } else {
            sub_204540(&from, &mid, 0.06f, colour, 0.0f);
            sub_204540(&mid, &to, 0.06f, colour, 0.0f);
        }
        if (i < 4) {
            if (mid.z - to.z < 0.0f)
                to.z += 0.3f;
            else
                to.z -= 0.3f;
            sub_204540(&to, &to, 0.01f, colour, 0.2f);
            to.y -= 0.03f;
            sub_204540(&to, &to, 0.01f, colour, 0.1f);
        }
    }
    sub_19D70(filter);
    sub_19650(blend);
}

void sub_2052F0(Prop *prop)
{
    if (prop->obj->unk1F6 & 8) {
        Vec3 lo, hi;
        int filter, blend;

        lo.x = dword_503C1C.x - dword_7B0CC0->unk370.x * 0.3f;
        lo.y = dword_503C1C.y - dword_7B0CC0->unk370.y * 0.3f;
        lo.z = dword_503C1C.z - dword_7B0CC0->unk370.z * 0.3f;
        hi.x = dword_503C1C.x + dword_7B0CC0->unk370.x * 0.3f;
        hi.y = dword_503C1C.y + dword_7B0CC0->unk370.y * 0.3f;
        hi.z = dword_503C1C.z + dword_7B0CC0->unk370.z * 0.3f;
        filter = sub_19D70(2);
        blend = sub_19650(2);
        sub_19C60(1);
        sub_1ED60(0);
        sub_204540(&lo, &hi, 5.0f, 0x7F7F7F7F, 0.0f);
        sub_1ED60(1);
        sub_19650(7);
        prop->flags = prop->flags & ~0x1000 | 0x200001;
        prop->unk014 = 0;
        sub_8F950(prop->obj, 0, 0);
        sub_8F950(prop->obj, 1, 0);
        sub_8F950(prop->obj, 2, 0);
        sub_1A0D0(32, 0, 0, dword_4E8CF0, dword_4E8CF4, 0);
        sub_19C60(0);
        sub_19D70(filter);
        sub_19650(blend);
    }
}

#define MODEL_PART(model, part) ((char *)(model) + ((part) - S32(model, 0)) * 200)

void sub_205460(Damage *hit)
{
    Prop *prop = hit->target;

    if (hit->type == 26) {
        prop->health -= hit->amount;
        if (prop->health <= 0.0f) {
            float m[16];
            Vec3 pos, dir;
            char *part = MODEL_PART(prop->obj->model, 2);

            dir.x = 0.0f;
            dir.y = -1.0f;
            dir.z = 0.0f;
            pos.x = prop->obj->mtx[2 * 16 + 12] + F32(part, 0x90);
            pos.y = prop->obj->mtx[2 * 16 + 13] + F32(part, 0x94);
            pos.z = prop->obj->mtx[2 * 16 + 14] + F32(part, 0x98);
            sub_A14B0((Mtx *)m, prop, 1, 0);
            matTransformPoint(m, &pos);
            pos.y -= 0.8f;
            ownerDisableEmitters(prop);
            sub_EFBD0(38, 23, &pos, &dir, 0, 0, 0.0f, 1);
            prop->health = prop->maxHealth = 0.0f;
            prop->flags &= ~0x10;
            sub_9E720(prop, 0);
            prop->obj->shownParts = 20;
            sub_16F470(prop, 8, 1, 2176, &pos, &dir, (syncRand() * (1.0f / 4294967296.0f) + 1.0f) * 200.0f);
            sub_2274C0(3, 1.5f);
            dword_75C03C->unk90 = 1;
            sub_46A00(1264, 0.1f, 1.0f, 0.95f);
        }
    }
}

void sub_205620(Prop *prop)
{
    Mover *data = prop->mover;

    data->prevOffset.x = data->offset.x;
    data->prevOffset.y = data->offset.y;
    data->prevOffset.z = data->offset.z;
    if (data->unkA0) {
        sub_153240(prop->obj->mtx);
        sub_153550(prop->obj->mtx + 16, data->offset.x, data->offset.y, data->offset.z);
        sub_153550(prop->obj->mtx + 2 * 16, data->offset.x, data->offset.y, data->offset.z);
        sub_153550(prop->obj->mtx + 4 * 16, data->offset.x, data->offset.y, data->offset.z);
        sub_153550(prop->obj->mtx + 5 * 16, data->offset.x, data->offset.y, data->offset.z);
        sub_153240(prop->obj->mtx + 3 * 16);
        prop->flags |= 0x200000;
    }
}

/* move along a route of two legs, two metres a second */
void sub_2056F0(Prop *prop)
{
    Mover *data = prop->mover;

    if (data->unkA0 >= 0 && data->unkA0 < 2 && prop->health > 0.0f) {
        float dt = dword_4E794C * (1.0f / dword_4E8CEC);

        data->unkA4 += dt;
        prop->flags018 |= 0x40;
        if (data->unkA4 > 0.0f) {
            Vec3 *from, *to;
            Vec3 d;
            float speed;
            int steps;

            if (data->unkA0)
                from = sub_877C0(dword_503C2C[data->unkA0].point, dword_503C2C[data->unkA0].prop);
            else
                from = &prop->unk0A8;
            to = sub_877C0(dword_503C2C[data->unkA0 + 1].point, dword_503C2C[data->unkA0 + 1].prop);
            d.x = to->x - from->x;
            d.y = to->y - from->y;
            d.z = to->z - from->z;
            if (data->unkA0) {
                data->offset.x = data->pos * d.x;
                data->offset.y = data->pos * d.y;
                data->offset.z = data->pos * d.z;
            } else {
                prop->pos.x = data->pos * d.x + from->x;
                prop->pos.y = data->pos * d.y + from->y;
                prop->pos.z = data->pos * d.z + from->z;
            }
            prop->flags018 |= 2;
            speed = 2.0f / (float)sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
            data->pos += speed * dt;
            steps = (int)floor(data->pos);
            data->pos -= steps;
            data->unkA0 += steps;
        }
    }
}



/* a guess: the original keeps the factor in a local of its own, as such a macro does */
#define SCALE(v, by) { \
    float scale = (by); \
    (v).x *= scale; \
    (v).y *= scale; \
    (v).z *= scale; \
}

/* slide to a point of another prop in two seconds. */
void sub_2058C0(Prop *prop)
{
    float dt = dword_4E794C * (1.0f / dword_4E8CEC);
    Vec3 *to = sub_877C0(37, prop->state);

    prop->timer += dt;
    prop->flags018 |= 0x40;
    if (to && prop->timer > 0.0f) {
        float time = prop->timer;
        float t = MAX(0.0f, MIN(2.0f, time)) * 0.5f;
        Vec3 d;

        d.x = to->x - prop->unk0A8.x;
        d.y = to->y - prop->unk0A8.y;
        d.z = to->z - prop->unk0A8.z;
        SCALE(d, t)
        prop->pos.x = prop->unk0A8.x + d.x;
        prop->pos.y = prop->unk0A8.y + d.y;
        prop->pos.z = prop->unk0A8.z + d.z;
    }
    if (prop->timer > 2.0f)
        sub_A5CE0(prop, 3, 0);
}

void sub_2059E0(Prop *prop)
{
    Prop *a = propFindByName('CND1');
    Prop *b = propFindByName('CND2');
    Prop *c = propFindByName('CPND');

    sub_2274C0(8, 0.0f);
    sub_A5CE0(prop, 0, 0);
    if (a && b) {
        sub_A5CE0(a, 3, sub_2058C0);
        sub_A5CE0(b, 3, sub_2058C0);
        a->flags018 |= 0x40;
        b->flags018 |= 0x40;
        b->timer = a->timer = -1.0f;
        b->state = 3;
        a->state = 4;
    }
    if (c) {
        Mover *data = c->mover;

        data->unkA4 = -2.2f;
        data->pos = 0.0f;
        data->unkA0 = 0;
        c->flags |= 0x11;
        c->flags018 |= 0x40;
        c->health = c->maxHealth = 5.0f;
        c->obj->shownParts = 19;
        sub_A5CE0(c, 3, sub_2056F0);
        sub_A5CE0(c, 2, sub_205620);
        sub_9E720(c, sub_205460);
    }
}

void sub_205B20(Damage *hit)
{
    Prop *prop = hit->target;

    prop->health -= hit->amount;
    if (hit->type == 26) {
        prop->timer += hit->amount;
        prop->state = 1;
    }
    if (prop->health <= 0.0f || hit->type == 36) {
        propFree(prop);
        sub_EFBD0(40, hit->type, &hit->target->pos, hit->direction, hit->weapon, 0, 0.0f, 1);
        if (dword_79094C == 2)
            sub_2274C0(3, 0.0f);
    }
}

/* two ways out of the level, a character that has to come through, and the fog */
void sub_205BC0(void)
{
    sub_1FD060();
    sub_1FEB00();
    if (dword_7B0C7C && (dword_7B0C7C->unkF54 == 4 || dword_7B0C7C->unkF54 == 3)) {
        Prop *a = propFindByName('HNA1');
        Prop *b = propFindByName('HNA2');

        if (a)
            dword_75C034 = 1;
        else if (dword_75C034 == 1)
            sub_2274C0(5, 0.0f);
        if (b)
            dword_75C034 = 2;
        else if (dword_75C034 == 2)
            sub_2274C0(6, 0.0f);
    }
    if (dword_7B0C7C && (dword_7B0C7C->unkF54 == 19 || dword_7B0C7C->unkF54 == 20)) {
        int i;

        for (i = g_numPlayers; i < dword_74C37C; i++) {
            Chr *chr = dword_7A3580[i];
            if (chr->def && chr->def->team == 'MECH')
                break;
        }
    }
    if (dword_75C03C->unk90 && sub_2273C0(3))
        sub_1FD350();
    else if (sub_2273C0(3) && (g_players[0].unk1568 == 10 || g_players[1].unk1568 == 10))
        sub_1FD1B0();
}

/* shooting-gallery target: turns up, runs along its track, stops, turns away */
void sub_205CF0(Prop *prop)
{
    int anim = modelGetAnimSlot(prop)->anim;
    int i;

    prop->pos.x = dword_503A60[prop->state].pos.x;
    prop->pos.y = dword_503A60[prop->state].pos.y;
    prop->pos.z = prop->unk0D0;
    if (sub_2273C0(3)) {
        prop->unk0CC *= 0.99f;
        sub_58670(prop->obj, prop->unk0CC);
    }
    if (anim == 2052) {
        float step = prop->unk0CC * (1.0f / dword_4E8CEC) * dword_4E7944 * 8.0f;
        if (step > absf(prop->pos.z - prop->timer)) {
            prop->pos.z = prop->timer;
            goto arrived;
        }
        if (prop->timer > prop->pos.z)
            prop->pos.z += step;
        else
            prop->pos.z -= step;
    }
    if (sub_59DD0(prop->obj)) {
arrived:
        if (dword_4E7944 && prop->unk0CC == 1.0f) {
            switch (anim) {
            case 2047:
            case 2048:
            case 2049:
                i = syncRand() % 6;
                if (dword_503A54[i] == anim)
                    i++;
                if (i < 3)
                    sub_5F460(prop, dword_503A54[i], 0.0f, 1.0f);
                else
                    sub_5F460(prop, 2050, 0.0f, 1.0f);
                break;
            case 2051:
                i = syncRand() % 3;
                sub_5F460(prop, dword_503A54[i], 0.0f, 1.0f);
                break;
            case 2050: {
                float z = prop->timer;
                while (z == prop->timer) {
                    z = (int)(RANDOM * (dword_503A60[prop->state].range + 7.9f) * 0.125f) * 8.0f + dword_503A60[prop->state].pos.z;
                }
                prop->timer = z;
                sub_5F460(prop, 2052, 0.0f, 1.0f);
                break;
            }
            case 2052:
                if (prop->pos.z == prop->timer)
                    sub_5F460(prop, 2051, 0.0f, 1.0f);
                else
                    sub_5BA00(prop->obj);
                break;
            }
        }
    }
    if (prop->pos.x > 100.0f)
        prop->heading = 180.0f;
    prop->unk0D0 = prop->pos.z;
}

void sub_205FC0(Action *action)
{
    int i;

    for (i = 0; i < 6; i++) {
        Prop *prop = propFindByName(action->def->target + i);
        if (prop) {
            sub_58670(prop->obj, 1.0f);
            sub_A5CE0(prop, 3, sub_205CF0);
            sub_A5CE0(prop, 2, sub_5CEF0);
            prop->state = i;
            prop->pos.x = dword_503A60[i].pos.x;
            prop->pos.y = dword_503A60[i].pos.y;
            prop->pos.z = dword_503A60[i].pos.z;
            if (prop->pos.x > 100.0f)
                prop->heading = 180.0f;
            prop->unk0D0 = prop->timer = prop->pos.z;
            prop->unk0CC = 1.0f;
        }
    }
}

/* Prop.data of the raft, model 1180 */
typedef struct Raft {
    char  pad00[0x10];
    float time;                 /* 0x10 seconds it has been afloat */
    char  pad14[0x94];
    float unkA8;                /* 0xA8 seconds, counts down */
    int   rises;                /* 0xAC it was pushed under */
} Raft;

/* a raft that floats about its place, or rises again after it was pushed under; a player who stands on it is carried along */
void sub_206090(Prop *prop)
{
    Chr *chr = dword_7B0C7C->prop->chr;
    Raft *raft = prop->data;

    if (dword_4E7944) {
        if (RANDOM <= 0.04f || (raft->rises == 1 && RANDOM <= 0.5f)) {
            if (prop->unk0C0 > 0.0f)
                prop->unk0E8 -= RANDOM;
            else
                prop->unk0E8 += RANDOM;
        }
        prop->unk0C0 += (1.0f / dword_4E8CEC) * prop->unk0E8;
        prop->unk0E8 *= 0.99f;
        switch (raft->rises) {
        case 1:
            raft->time = 0.0f;
            if (prop->unk0A8.y > prop->pos.y) {
                if (prop->unk0A8.y - 2.0f > prop->pos.y)
                    prop->unk0B8 += 1.0f / dword_4E8CEC;
                prop->unk0B4 *= 0.99f;
                prop->unk0B8 *= 0.99f;
                prop->unk0BC *= 0.99f;
                prop->pos.x += (1.0f / dword_4E8CEC) * prop->unk0B4;
                prop->pos.y += (1.0f / dword_4E8CEC) * prop->unk0B8;
                prop->pos.z += (1.0f / dword_4E8CEC) * prop->unk0BC;
                prop->unk0E8 += (RANDOM - 0.5f) * 0.5f;
            } else {
                raft->rises = 0;
            }
            break;
        case 0: {
            Vec3 push, away;

            push.x = (RANDOM - 0.5f) * 2.0f;
            push.y = (RANDOM - 0.5f) * 2.0f;
            push.z = (RANDOM - 0.5f) * 2.0f;
            prop->unk0B4 += (1.0f / dword_4E8CEC) * push.x;
            prop->unk0B8 += (1.0f / dword_4E8CEC) * push.y;
            prop->unk0BC += (1.0f / dword_4E8CEC) * push.z;
            prop->unk0B4 *= 0.99f;
            prop->unk0B8 *= 0.99f;
            prop->unk0BC *= 0.99f;
            prop->pos.x += (1.0f / dword_4E8CEC) * prop->unk0B4;
            prop->pos.y += (1.0f / dword_4E8CEC) * prop->unk0B8;
            prop->pos.z += (1.0f / dword_4E8CEC) * prop->unk0BC;
            raft->time += (1.0f / dword_4E8CEC) * dword_4E7944;
            away.z = prop->pos.z - prop->unk0A8.z;
            away.y = prop->pos.y - prop->unk0A8.y;
            away.x = prop->pos.x - prop->unk0A8.x;
            if ((away.x * away.x) + (away.y * away.y) + (away.z * away.z) > 2.0f) {
                Vec3 home;

                home.x = prop->unk0A8.x - prop->pos.x;
                home.y = prop->unk0A8.y - prop->pos.y;
                home.z = prop->unk0A8.z - prop->pos.z;
                if ((prop->unk0B4 * home.x) + (prop->unk0B8 * home.y) + (prop->unk0BC * home.z) < 0.0f) {
                    prop->unk0B4 = 0.0f - prop->unk0B4;
                    prop->unk0B8 = 0.0f - prop->unk0B8;
                    prop->unk0BC = 0.0f - prop->unk0BC;
                }
            }
            raft->unkA8 -= (1.0f / dword_4E8CEC) * dword_4E7944;
            if (raft->unkA8 < 0.0f)
                raft->unkA8 = 0.0f;
            break;
        }
        }
        if (chr->unkC04 == prop && chr->unkC00 != prop->unk1F0[0]) {
            Vec3 pos, prev;
            float now, before, z;

            pos.x = prop->pos.x;
            pos.y = prop->pos.y;
            pos.z = prop->pos.z;
            prev.x = prop->prevPos.x;
            prev.y = prop->prevPos.y;
            prev.z = prop->prevPos.z;
            now = prop->unk0C0 * 0.017453292f;
            before = prop->prevAngles[0] * 0.017453292f;
            z = dword_7B0C7C->unk0B0 - prev.z;
            dword_7B0C7C->unk0B0 += (COSINE(now) - COSINE(before)) * z;
            dword_7B0C7C->unk0AC += (SINE(now) - SINE(before)) * z;
            dword_7B0C7C->unk0A8 += pos.x;
            dword_7B0C7C->unk0AC += pos.y;
            dword_7B0C7C->unk0B0 += pos.z;
            dword_7B0C7C->unk0A8 -= prev.x;
            dword_7B0C7C->unk0AC -= prev.y;
            dword_7B0C7C->unk0B0 -= prev.z;
            sub_D1E20(dword_7B0C7C, dword_7B0C7C->unk0A8, dword_7B0C7C->unk0AC + F32(dword_7B0C7C, 0x98) + dword_7B0C7C->eyeHeight, dword_7B0C7C->unk0B0);
            if (RANDOM < (1.0f / dword_4E8CEC) * dword_4E794C * 7.0f)
                sub_217B0(1249 + (syncRand() & 3), sub_A5A60(prop));
        }
        prop->flags018 |= 2;
    }
}

void sub_2004E0(Prop *prop);
void sub_200660(Prop *prop);
void sub_2007D0(Prop *prop);
void sub_2012F0(Prop *prop);
void sub_2014C0(Damage *hit);
void sub_2015D0(Prop *prop);
void sub_202370(Prop *prop);
void sub_2023A0(Damage *hit);
void sub_202420(Prop *prop);
void sub_202890(Prop *prop);
void sub_203190(Prop *prop);
void sub_203250(Damage *hit);
void sub_218740(Prop *prop);
void sub_1FE960(Damage *hit);

#define NUM_SPARKS (byte_7DE455 == 10 && g_numPlayers > 1 ? 20 : 50)
extern float dword_503AC0, dword_503AC4;
extern struct { Vec3 pos; int unk0C[3]; } dword_503AC8[2];

/* Prop.data of the models 1181 to 1184, 64 bytes */
typedef struct ArmData { int unk00[9]; int unk24, unk28, unk2C, unk30, unk34, unk38, unk3C; } ArmData;
ASSERT_SIZE(ArmData, 64);

static __inline void startEmitters(Prop *prop, float scale)
{
    int i;

    for (i = 0; i < prop->numEmitters; i++) {
        if (emitterValid(prop->emitters[i])) {
            sub_10EB10(prop->emitters[i], scale, scale);
            emitterSetOwnerNoFollow(prop->emitters[i], prop);
        }
    }
}

/* a new prop of the level: sets its handlers by model */
void sub_206810(Prop *prop, PropSetup *setup)
{
    int i;

    switch (prop->modelNum) {
    case 1180: {
        Raft *raft = prop->data;
        Wall **old = prop->unk1F0;
        Wall **walls = (Wall **)sub_A59F0((int)prop, (int)setup, prop->numUnk1F0 * 4 + 320);
        Wall *wall = (Wall *)(walls + prop->numUnk1F0 + 2);
        int n;

        sub_A5CE0(prop, 3, sub_206090);
        prop->unk1F0 = walls;
        memset(wall, 0, 132);
        memcpy(prop->unk1F0, old, prop->numUnk1F0 * 4);
        if (prop->unk1F0[0])
            prop->unk1F0[0]->unk08 &= ~0x10;
        for (n = 0; n < 2; n++) {
            WallPoint *end;

            prop->unk1F0[prop->numUnk1F0] = wall;
            wall->numPoints = 4;
            wall->unk10 = 0.0f;
            wall->unk0C = 0;
            FIELD(short, wall, 0xA) = 0;
            wall->unk04 = 0;
            wall->unk08 = 0;
            wall->minX = prop->pos.x - 2.0f;
            wall->maxX = prop->pos.x + 2.0f;
            wall->minZ = prop->pos.z - 2.0f;
            wall->maxZ = prop->pos.z + 2.0f;
            prop->pos.y += 3.0f;
            *(int *)&wall->points[0].pos.x = *(int *)&prop->pos.x;
            *(int *)&wall->points[0].pos.y = *(int *)&prop->pos.y;
            *(int *)&wall->points[0].pos.z = *(int *)&prop->pos.z;
            wall->points[0].pos.x -= 2.0f;
            wall->points[0].pos.z -= 2.0f;
            *(int *)&wall->points[1].pos.x = *(int *)&prop->pos.x;
            *(int *)&wall->points[1].pos.y = *(int *)&prop->pos.y;
            *(int *)&wall->points[1].pos.z = *(int *)&prop->pos.z;
            wall->points[1].pos.x -= 2.0f;
            wall->points[1].pos.z += 2.0f;
            *(int *)&wall->points[2].pos.x = *(int *)&prop->pos.x;
            *(int *)&wall->points[2].pos.y = *(int *)&prop->pos.y;
            *(int *)&wall->points[2].pos.z = *(int *)&prop->pos.z;
            wall->points[2].pos.x += 2.0f;
            wall->points[2].pos.z += 2.0f;
            *(int *)&wall->points[3].pos.x = *(int *)&prop->pos.x;
            *(int *)&wall->points[3].pos.y = *(int *)&prop->pos.y;
            *(int *)&wall->points[3].pos.z = *(int *)&prop->pos.z;
            wall->points[3].pos.x += 2.0f;
            wall->points[3].pos.z -= 2.0f;
            prop->pos.y -= 3.0f;
            prop->numUnk1F0++;
            end = &wall->points[wall->numPoints];
            *(int *)&end->pos.x = *(int *)&wall->points[0].pos.x;
            *(int *)&end->pos.y = *(int *)&wall->points[0].pos.y;
            *(int *)&end->pos.z = *(int *)&wall->points[0].pos.z;
            ((int *)&end->unk0C)[0] = *(int *)&wall->points[1].pos.x;
            ((int *)&end->unk0C)[1] = *(int *)&wall->points[1].pos.y;
            ((int *)&end->unk0C)[2] = *(int *)&wall->points[1].pos.z;
            wall = (Wall *)((char *)wall + 156);
        }
        prop->flags |= 0x50;
        prop->unk218 = prop->pos.y;
        raft->rises = 2;
        raft->unkA8 = 7.0f;
        prop->unk0E8 = (RANDOM - 0.5f) * 4.0f;
        sub_9E720(prop, sub_1FE960);
        for (i = 0; i < prop->numEmitters; i++) {
            if (emitterValid(prop->emitters[i])) {
                sub_10EB10(prop->emitters[i], 0.323f, 0.323f);
                emitterSetOwnerNoFollow(prop->emitters[i], prop);
            }
        }
        break;
    }
    case 1219:
        prop->flags |= 0x40000000;
        prop->roomNum = 213;
        break;
    case 1172:
        prop->obj->shownParts = 1;
        break;
    case 1174:
        prop->timer = 1.0f;
        sub_A5CE0(prop, 3, sub_2004E0);
        if (setup->unk00 == 'CNBT') {
            prop->flags |= 4;
            sub_A5CE0(prop, 0, sub_2059E0);
        }
        break;
    case 1176:
        dword_75C040 = sub_A59F0((int)prop, (int)setup, NUM_SPARKS * sizeof(BallSpark));
        memset(dword_75C040, 0, NUM_SPARKS * sizeof(BallSpark));
        dword_503AC0 = 2.0f;
        dword_503AC4 = 2.0f;
        prop->timer = 0.0f;
        prop->flags09C |= 0x30;
        prop->flags |= 0x70;
        prop->health = prop->maxHealth = 0.0f;
        prop->unk032 = 2;
        prop->obj->shownParts = 4;
        if (prop->body) {
            bodyAddFlags(prop->body, 0x400000);
            bodyClearFlags(prop->body, 0x100);
        }
        sub_A5CE0(prop, 3, sub_2007D0);
        sub_A5CE0(prop, 2, sub_2012F0);
        sub_9E720(prop, sub_2014C0);
        break;
    case 1192:
        prop->timer = 1.0f;
        prop->unk0D0 = 0.0f;
        sub_A5CE0(prop, 3, sub_2015D0);
        break;
    case 1181: {
        ArmData *arm = (ArmData *)(prop->data = sub_A59F0((int)prop, (int)setup, sizeof(ArmData)));

        memset(arm, 0, sizeof(ArmData));
        arm->unk24 = 1;
        arm->unk34 = 1;
        arm->unk28 = 2;
        break;
    }
    case 1182:
    case 1183:
    case 1184: {
        ArmData *arm = (ArmData *)(prop->data = sub_A59F0((int)prop, (int)setup, sizeof(ArmData)));

        memset(arm, 0, sizeof(ArmData));
        arm->unk24 = 0;
        break;
    }
    case 1186:
    case 1187:
    case 1188:
        prop->timer = 0.0f;
        prop->state = 0;
        prop->flags |= 0x10;
        prop->sound22C = -1;
        sub_9E720(prop, sub_2023A0);
        sub_A5CE0(prop, 3, sub_202420);
        sub_A5CE0(prop, 10, sub_202890);
        break;
    case 1189:
        prop->flags |= 0x10;
        prop->timer = 0.0f;
        sub_A5CE0(prop, 3, sub_203190);
        sub_9E720(prop, sub_203250);
        break;
    case 1177:
    case 1178:
        sub_A5CE0(prop, 2, sub_200660);
        break;
    case 1198:
    case 1199: {
        i = 0;
        prop->flags &= ~1;
        prop->timer = 0.0f;
        if (prop->modelNum == 1199)
            i = 1;
        dword_75C03C->shown[i] = prop;
        prop->pos.x = dword_503AC8[i].pos.x + dword_503C10.x;
        prop->pos.y = dword_503AC8[i].pos.y + dword_503C10.y;
        prop->pos.z = dword_503AC8[i].pos.z + dword_503C10.z;
        sub_966E0(prop->obj, 1, 0.0f);
        sub_A5CE0(prop, 2, sub_204080);
        sub_A5CE0(prop, 3, sub_203930);
        sub_A5CE0(prop, 10, sub_204CD0);
        break;
    }
    case 1193:
    case 1194:
    case 1195:
        prop->flags &= ~1;
    case 1196:
        if (prop->modelNum == 1193)
            dword_75C03C->grown[1] = prop;
        if (prop->modelNum == 1194)
            dword_75C03C->grown[3] = prop;
        if (prop->modelNum == 1195) {
            dword_75C03C->grown[2] = prop;
            sub_A5CE0(prop, 10, sub_2052F0);
        }
        if (prop->modelNum == 1196) {
            dword_503C10.x = prop->pos.x;
            dword_503C10.y = prop->pos.y;
            dword_503C10.z = prop->pos.z;
            dword_75C03C->grown[0] = prop;
            sub_A5CE0(prop, 10, sub_204E20);
            sub_A5CE0(prop, 3, sub_203980);
        }
        dword_75C03C->numGrown = 0;
        sub_966E0(prop->obj, 1, 0.0f);
        sub_A5CE0(prop, 2, sub_204080);
        break;
    case 1209:
    case 1210:
    case 1211:
        prop->state = 0;
        prop->timer = 1.0f;
        sub_A5CE0(prop, 3, sub_2044C0);
        break;
    case 1203: {
        Mover *mover = prop->mover;

        sub_A5CE0(prop, 0, sub_202370);
        prop->obj->shownParts = 1;
        prop->flags |= 4;
        mover->unkA4 = 10.0f;
        break;
    }
    case 1208:
        for (i = 0; i < prop->numEmitters; i++) {
            if (emitterValid(prop->emitters[i])) {
                sub_10EB10(prop->emitters[i], 0.323f, 0.323f);
                emitterSetOwnerNoFollow(prop->emitters[i], prop);
            }
        }
        if (setup && setup->unk00 == 'CPND') {
            prop->flags &= ~1;
            prop->health = prop->maxHealth = 5.0f;
            prop->obj->shownParts = 0x13;
        }
        break;
    case 1159:
    case 1353:
        prop->state = 0;
        prop->maxHealth = prop->health = 2.0f;
        prop->flags |= 0x10;
        for (i = 0; i < prop->numEmitters; i++) {
            if (emitterValid(prop->emitters[i])) {
                sub_10EB10(prop->emitters[i], 0.075f, 0.075f);
                emitterSetOwnerNoFollow(prop->emitters[i], prop);
            }
        }
        sub_9E720(prop, sub_205B20);
        sub_A5CE0(prop, 3, sub_218740);
        prop->body = sub_16C170(prop, 1);
        sub_172760(prop->body, prop, 3, -1, 0x200D80);
        break;
    }
}
