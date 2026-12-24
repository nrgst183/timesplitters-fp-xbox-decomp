/* 0x28D0C0 - 0x292540, the boss in the arena with the pillars (0x2E04 bytes, allocated by sub_28D6D0) */
#include <math.h>
#include "actors.h"
#include "game.h"
#include "weapons.h"
#include "sound.h"
#include "random.h"
#include "pillars.h"
#include "physics.h"
#include "effects.h"
#include "model.h"
#include "rooms.h"
#include "draw.h"
#include "maths.h"
#include "level.h"
#include "texture.h"
#include "embers.h"
#include "state.h"
#include "hits.h"



#define BOSS_POS       FIELD(Vec3, dword_75F5E8, 0x1CFC)
#define BOSS_TARGET    FIELD(Vec3, dword_75F5E8, 0x1D14)
#define PILLARS        ((Pillar *)(dword_75F5E8 + 0x11A0))
#define ARENA_VEC(o)   ((Vec3 *)(dword_75F5E8 + (o)))
#define ARENA_FLAGS    FIELD(int, dword_75F5E8, 0x2DF4)
#define BEAM(i)        (dword_75F5E8 + (i) * 92)           /* records of 92 bytes, fields from 0x2BFC on */
#define BEAM_POS(b)    FIELD(Vec3, b, 0x2BFC)
#define BEAM_COUNT(b)  FIELD(int, b, 0x2C1C)
#define BEAM_PLANES(b) FIELD(Plane *, b, 0x2C20)

typedef struct Beam {           /* 92 bytes, one of the three weapons of the boss that sweep */
    Vec3  axes[3];              /* 0x00 the last one is the direction it points in */
    Vec3  pos;                  /* 0x24 */
    float time;                 /* 0x30 ticks since the last shot */
    float angle;                /* 0x34 radians */
    float spin;                 /* 0x38 radians, of its rays around the direction */
    float spread;               /* 0x3C radians between the direction and the rays */
    int   rising;               /* 0x40 1: angle grows */
    int   count;                /* 0x44 rays */
    Plane *rays;                /* 0x48 direction and length */
    float maxAngle, minAngle;   /* 0x4C */
    float health;               /* 0x54 */
    Prop *broken;               /* 0x58 the piece that fell off */
} Beam;
ASSERT_SIZE(Beam, 92);

typedef struct Arena {          /* 0x2E04 bytes. Names are guesses unless unkXX */
    int   active;               /* 0x0000 */
    PillarBoss floor;           /* 0x0004 */
    int   nextPillar;           /* 0x1CE0 */
    char  pad1CE4[8];
    float way[2];               /* 0x1CEC x and z of the cell it walks to */
    CellPos wayCell;            /* 0x1CF4 */
    Vec3  pos;                  /* 0x1CFC */
    Vec3  centre;               /* 0x1D08 */
    Vec3  target;               /* 0x1D14 */
    int   facing, wanted;       /* 0x1D20 directions, 0 to 3 as in pillars.c */
    int   turns;                /* 0x1D28 quarters left, by sign */
    float walkSpeed, walkGain;  /* 0x1D2C */
    float turnSpeed, turnGain;  /* 0x1D34 */
    Vec3  side[2];              /* 0x1D3C two more weapons */
    Vec3  sidePos[2];           /* 0x1D54 their muzzles */
    Vec3  sideDir[2];           /* 0x1D6C */
    float sideHealth[2];        /* 0x1D84 */
    int   sideTime[2];          /* 0x1D8C */
    Vec3  unk1D94;
    Vec3  unk1DA0;
    Vec3  muzzle[2];            /* 0x1DAC */
    float unk1DC4;
    Drop  drops[300];           /* 0x1DC8 */
    Beam  beams[3];             /* 0x2BD8 */
    Plane rays[5];              /* 0x2CEC of the beams: 3, 1 and 1 */
    float glow[5][8];           /* 0x2D3C for sub_2AE400 */
    int   found;                /* 0x2DDC 1: a beam has touched the target */
    int   foundTime;            /* 0x2DE0 ticks until it is lost */
    float recoil;               /* 0x2DE4 */
    int   mode;                 /* 0x2DE8 state that follows when it has arrived */
    int   tries;                /* 0x2DEC times it was chosen again */
    float modeTime;             /* 0x2DF0 seconds */
    int   parts;                /* 0x2DF4 bits: beams 1, 2, 4, weapons at the side 8 and 0x20 */
    int   turned;               /* 0x2DF8 1 or -1: a quarter turn has been played */
    float time;                 /* 0x2DFC seconds in some of the states */
    int   aimed;                /* 0x2E00 bits: beams that are on */
} Arena;
ASSERT_SIZE(Arena, 0x2E04);
ASSERT_OFFSET(Arena, pos, 0x1CFC);
ASSERT_OFFSET(Arena, sideHealth, 0x1D84);
ASSERT_OFFSET(Arena, beams, 0x2BD8);
ASSERT_OFFSET(Arena, parts, 0x2DF4);

#define ARENA ((Arena *)dword_75F5E8)

extern float dword_78B1E4;      /* how far it has to walk */


int  sub_28E530(int index);
void sub_28E770(int index, float heading);
void sub_28E6F0(Prop *prop);


static __inline void glowInit(float *glow)
{
    glow[1] = 1.0f;
    glow[2] = 1.0f;
    glow[3] = 0.7f;
    glow[0] = 0.0f;
    glow[4] = 0.0f;
    glow[5] = 0.0f;
    glow[6] = 0.0f;
    glow[7] = 0.1f;
}

void sub_28D0C0(void)
{
    int i;
    ARENA->active = 0;
    for (i = 0; i < 5; i++) {
        ARENA->rays[i].normal.x = 0.0f;
        ARENA->rays[i].normal.y = 0.0f;
        ARENA->rays[i].normal.z = 0.0f;
        ARENA->rays[i].d = 0.0f;
    }
    ARENA->facing = 0;
    ARENA->wanted = 0;
    ARENA->walkSpeed = 0.0f;
    ARENA->walkGain = 0.0f;
    ARENA->turnSpeed = 0.0f;
    ARENA->turnGain = 0.0f;
    ARENA->sideTime[0] = 0;
    ARENA->sideTime[1] = 0;
    ARENA->beams[0].angle = 0.0f;
    ARENA->beams[1].angle = 1.0f;
    ARENA->beams[2].angle = -1.0f;
    ARENA->recoil = 0.0f;
    ARENA->turned = 0;
    ARENA->time = 0.0f;
    ARENA->aimed = 0;
    for (i = 0; i < 3; i++) {
        ARENA->beams[i].time = 0.0f;
        ARENA->beams[i].minAngle = ARENA->beams[i].angle - 1.0f;
        ARENA->beams[i].maxAngle = ARENA->beams[i].angle + 1.0f;
        ARENA->beams[i].rising = 1;
        ARENA->beams[i].spin = 0.0f;
        ARENA->beams[i].spread = 0.2617994f;
        ARENA->beams[i].broken = 0;
    }
    ARENA->beams[0].health = 0.0f;
    ARENA->beams[1].health = 0.0f;
    ARENA->beams[2].health = 0.0f;
    glowInit(ARENA->glow[0]);
    glowInit(ARENA->glow[1]);
    glowInit(ARENA->glow[2]);
    glowInit(ARENA->glow[3]);
    glowInit(ARENA->glow[4]);
    ARENA->sideHealth[0] = 0.0f;
    ARENA->sideHealth[1] = 0.0f;
    ARENA->unk1DC4 = 0.0f;
    ARENA->found = 0;
    ARENA->foundTime = 0;
    ARENA->beams[0].count = 3;
    ARENA->beams[1].count = 1;
    ARENA->beams[2].count = 1;
    ARENA->beams[0].rays = &ARENA->rays[0];
    ARENA->beams[1].rays = &ARENA->rays[3];
    ARENA->beams[2].rays = &ARENA->rays[4];
    ARENA->parts = 0x2F;
    ARENA->tries = 0;
    ARENA->modeTime = 0.0f;
    sub_2A93D0(ARENA->floor.cells[0], &ARENA->floor.room, ARENA->floor.blocks, ARENA->floor.walls, &ARENA->floor.bossPos,
               &ARENA->floor.playerPos, 283.45f, 61.2f);
    sub_2AA200(ARENA->floor.pillars, &ARENA->floor);
    ARENA->nextPillar = 0;
    sub_2AD320(ARENA->drops);
    sub_2A8380(texGetId(771));
}

/* draw the arena, the beams and the glow of the weapons that are left */
void sub_28D710(void)
{
    if (!ARENA || !ARENA->active)
        return;
    sub_2AD2E0(ARENA->floor.pillars, &ARENA->floor);
    if ((ARENA->parts & 1) && (ARENA->aimed & 1)) {
        sub_2ADB40(ARENA->drops, dword_7B0CC0->mtx208, &ARENA->beams[0].pos, &ARENA->beams[0].rays[0], ARENA->beams[0].rays[0].d);
        sub_2ADFA0(ARENA->drops, dword_7B0CC0->mtx208, &ARENA->beams[0].pos, &ARENA->beams[0].rays[1], ARENA->beams[0].rays[1].d, 0.35f);
        sub_2ADFA0(ARENA->drops, dword_7B0CC0->mtx208, &ARENA->beams[0].pos, &ARENA->beams[0].rays[2], ARENA->beams[0].rays[2].d, 0.75f);
        sub_2AE400(ARENA->glow[0], &ARENA->beams[0].pos, ARENA->beams[0].health * (1.0f / 30.0f), dword_7B0CC0->mtx208);
    }
    if ((ARENA->parts & 2) && (ARENA->aimed & 2)) {
        sub_2ADB40(ARENA->drops, dword_7B0CC0->mtx208, &ARENA->beams[1].pos, ARENA->beams[1].rays, ARENA->beams[1].rays->d);
        sub_2AE400(ARENA->glow[1], &ARENA->beams[1].pos, ARENA->beams[1].health * 0.05f, dword_7B0CC0->mtx208);
    }
    if ((ARENA->parts & 4) && (ARENA->aimed & 4)) {
        sub_2ADB40(ARENA->drops, dword_7B0CC0->mtx208, &ARENA->beams[2].pos, ARENA->beams[2].rays, ARENA->beams[2].rays->d);
        sub_2AE400(ARENA->glow[2], &ARENA->beams[2].pos, ARENA->beams[2].health * 0.05f, dword_7B0CC0->mtx208);
    }
    if (ARENA->parts & 8)
        sub_2AE400(ARENA->glow[3], &ARENA->side[0], ARENA->sideHealth[0] * 0.05f, dword_7B0CC0->mtx208);
    if (ARENA->parts & 0x20)
        sub_2AE400(ARENA->glow[4], &ARENA->side[1], ARENA->sideHealth[1] * 0.05f, dword_7B0CC0->mtx208);
    sub_2A8FC0(dword_7B0CC0->mtx208);
    if (byte_7DE455 == 10 && g_numPlayers > 1)
        return;
    sub_19D70(1);
    sub_2A7F30(dword_7B0CC0->mtx208, 2.5f);
}

/* make a part of the model small: only the first column and the first element of the others(?) */
static __inline void hidePart(float *m)
{
    m[0] = 0.01f;
    m[1] = 0.01f;
    m[2] = 0.01f;
    m[4] = 0.01f;
    m[8] = 0.01f;
}

/* place the parts of the model that carry the beams, and hide those that are broken.
   NONMATCHING: the copy of the matrix stands before the store of at.y instead of behind the load of at.z; otherwise identical.
   Differential test: INCOMPLETE (seeds 1, 77 and 5303), instruction limit, 42% executed, no run different */
void sub_28DA10(Prop *boss)
{
    Mtx turn, old;
    Vec3 at;
    int i;
    sub_5CEF0(boss);
    sub_153440(&turn, ARENA->beams[0].angle);
    at.x = boss->obj->mtx[3 * 16 + 12];
    at.y = boss->obj->mtx[3 * 16 + 13];
    at.z = boss->obj->mtx[3 * 16 + 14];
    old = *(Mtx *)&boss->obj->mtx[3 * 16];
    sub_286380(&boss->obj->mtx[3 * 16], (float *)&old, (float *)&turn);
    if (ARENA->parts & 1) {
        boss->obj->mtx[5 * 16 + 12] += boss->obj->mtx[5 * 16] * ARENA->recoil;
        boss->obj->mtx[5 * 16 + 13] += boss->obj->mtx[5 * 16 + 1] * ARENA->recoil;
        boss->obj->mtx[5 * 16 + 14] += boss->obj->mtx[5 * 16 + 2] * ARENA->recoil;
        for (i = 4; i <= 5; i++) {
            boss->obj->mtx[i * 16 + 12] -= at.x;
            boss->obj->mtx[i * 16 + 13] -= at.y;
            boss->obj->mtx[i * 16 + 14] -= at.z;
            matMul(&boss->obj->mtx[i * 16], &boss->obj->mtx[i * 16], &turn);
            boss->obj->mtx[i * 16 + 12] += at.x;
            boss->obj->mtx[i * 16 + 13] += at.y;
            boss->obj->mtx[i * 16 + 14] += at.z;
        }
    } else {
        hidePart(&boss->obj->mtx[4 * 16]);
        hidePart(&boss->obj->mtx[5 * 16]);
    }
    if (ARENA->parts & 2) {
        float *m;
        sub_153440(&turn, ARENA->beams[1].angle);
        m = &boss->obj->mtx[6 * 16];
        old = *(Mtx *)m;
        sub_286380(m, (float *)&old, (float *)&turn);
    } else
        hidePart(&boss->obj->mtx[6 * 16]);
    if (ARENA->parts & 4) {
        float *m;
        sub_153440(&turn, ARENA->beams[2].angle);
        m = &boss->obj->mtx[8 * 16];
        old = *(Mtx *)m;
        sub_286380(m, (float *)&old, (float *)&turn);
    } else
        hidePart(&boss->obj->mtx[8 * 16]);
}

void sub_28DD50(Prop *boss)
{
    float x = ARENA_VEC(0x1CFC)->x - ARENA_VEC(0x1D14)->x;
    float z = ARENA_VEC(0x1CFC)->z - ARENA_VEC(0x1D14)->z;
    if ((x * x) + (z * z) < 86.0f) {
        if ((ARENA_FLAGS & 8) && S32(dword_75F5E8, 0x1D8C) > 50) {
            Chr *chr = boss->chr;
            Prop *target = g_players[0].prop;
            struct Projectile *shot;
            sub_217B0(3175, ARENA_VEC(0x1D54));
            shot = sub_EA9C0(14, ARENA_VEC(0x1D54), ARENA_VEC(0x1D6C), 0.2f, boss, chr, 2, 0, boss->roomNum, 0x2000000E, 12, 0.1f);
            FIELD(Prop *, shot, 0x19C) = target;
            S32(dword_75F5E8, 0x1D8C) = 0;
        }
        if ((ARENA_FLAGS & 0x20) && S32(dword_75F5E8, 0x1D90) > 50) {
            Chr *chr = boss->chr;
            Prop *target = g_players[0].prop;
            struct Projectile *shot;
            sub_217B0(3175, ARENA_VEC(0x1D60));
            shot = sub_EA9C0(14, ARENA_VEC(0x1D60), ARENA_VEC(0x1D78), 0.2f, boss, chr, 2, 0, boss->roomNum, 0x2000000E, 12, 0.1f);
            FIELD(Prop *, shot, 0x19C) = target;
            S32(dword_75F5E8, 0x1D90) = 0;
        }
    }
    if (ARENA_FLAGS & 8) {
        S32(dword_75F5E8, 0x1D8C)++;
        if (F32(dword_75F5E8, 0x1D84) < 0.0f) {
            sub_EFBD0(32, 23, ARENA_VEC(0x1D54), 0, 0, 0, 0.0f, 1);
            ARENA_FLAGS &= ~8;
        }
    }
    if (ARENA_FLAGS & 0x20) {
        S32(dword_75F5E8, 0x1D90)++;
        if (F32(dword_75F5E8, 0x1D88) < 0.0f) {
            sub_EFBD0(32, 23, ARENA_VEC(0x1D60), 0, 0, 0, 0.0f, 1);
            ARENA_FLAGS &= ~0x20;
        }
    }
}

static __forceinline void askState(Chr *chr, int state)
{
    if (chr->state != state)
        chr->nextState = state;
}

static __forceinline void soundAt(int id, Vec3 *pos, float volume)
{
    SoundRequest s;
    sub_45390(&s);
    s.volume = volume;
    s.hasPos = 1;
    s.id = id;
    s.pos.x = pos->x;
    s.pos.y = pos->y;
    s.pos.z = pos->z;
    sub_45820(&s);
}

static __forceinline void soundFrom(int id, Vec3 *pos)
{
    SoundRequest s;
    sub_45390(&s);
    s.hasPos = 1;
    s.id = id;
    s.pos.x = pos->x;
    s.pos.y = pos->y;
    s.pos.z = pos->z;
    sub_45820(&s);
}

static __forceinline void playSound(int id, float volume)
{
    SoundRequest s;
    sub_45390(&s);
    s.id = id;
    s.volume = volume;
    sub_45820(&s);
}

static __forceinline void fireMuzzle(Prop *boss, int which, int number, int group)
{
    Mtx m, muzzle;
    Vec3 dir;
    RoomMesh *part;
    Vec3 *box;
    sub_A14B0(&m, boss, 1, 0);
    part = (RoomMesh *)boss->obj->model + (number - boss->obj->model->numParts);
    box = part->box2;
    ARENA->muzzle[which].x = box[1].x - box[0].x;
    ARENA->muzzle[which].y = box[1].y - box[0].y;
    ARENA->muzzle[which].z = box[1].z - box[0].z;
    ARENA->muzzle[which].x = (ARENA->muzzle[which].x * 0.5f) + box[0].x;
    ARENA->muzzle[which].y = (ARENA->muzzle[which].y * 0.5f) + box[0].y;
    ARENA->muzzle[which].z = (ARENA->muzzle[which].z * 0.5f) + box[0].z;
    matTransformPoint(boss->obj->mtx + part->matrix * 16, &ARENA->muzzle[which]);
    matTransformPoint(&m, &ARENA->muzzle[which]);
    matMul(&muzzle, boss->obj->mtx + part->matrix * 16, &m);
    ARENA->muzzle[which].x += muzzle.m[0][0];
    ARENA->muzzle[which].y += muzzle.m[0][1];
    ARENA->muzzle[which].z += muzzle.m[0][2];
    dir.x = (randomFloat() * 0.1f) + muzzle.m[0][0] - 0.05f;
    dir.y = (randomFloat() * 0.1f) - 0.05f;
    dir.z = (randomFloat() * 0.1f) + muzzle.m[0][2] - 0.05f;
    soundFrom(3175, &ARENA->muzzle[which]);
    sub_DFEC0(0, 0, 2.0f, -1, &ARENA->muzzle[which], &dir, -1);
    sub_EA9C0(9, &ARENA->muzzle[which], &dir, 1.0f, boss, 0, 6, 0, boss->roomNum, group, 22, 0.1f);
}

/* fire from the hands, when the animation says so */
void sub_28DF60(Prop *boss)
{
    if (sub_61570(boss, 1))
        fireMuzzle(boss, 0, 33, 0x2010000E);
    if (sub_61570(boss, 2))
        fireMuzzle(boss, 1, 29, 0x2010000A);
}

/* cut the first ray of a record that passes within 2 of the boss's target. 1 when there was one. */
int sub_28E530(int index)
{
    char *b = BEAM(index);
    int i;
    for (i = 0; i < BEAM_COUNT(b); i++) {
        Vec3 v;
        float d;
        v.x = BOSS_TARGET.x - BEAM_POS(b).x;
        v.y = BOSS_TARGET.y - BEAM_POS(b).y;
        v.z = BOSS_TARGET.z - BEAM_POS(b).z;
        d = v.x * v.x + v.y * v.y + v.z * v.z;
        if (BEAM_PLANES(b)[i].d * BEAM_PLANES(b)[i].d > d) {
            float along = BEAM_PLANES(b)[i].normal.x * v.x + BEAM_PLANES(b)[i].normal.y * v.y + BEAM_PLANES(b)[i].normal.z * v.z;
            if (along > 0.0f && d - along * along < 4.0f) {
                BEAM_PLANES(b)[i].d = (float)sqrt(d) - 0.1f;
                return 1;
            }
        }
    }
    return 0;
}

/* NONMATCHING: the original loads 0.03 before the test, ours after it. difftest SAME (200 runs, 100% executed) */
int sub_28E650(void)
{
    int i, idle = S32(dword_75F5E8, 0x2DDC) == 0;
    if (idle)
        for (i = 0; i < 5; i++)
            F32(dword_75F5E8, 0x2D3C + i * 32) += 0.03f;
    return idle;
}

void sub_28E6F0(Prop *prop)
{
    S32(prop, 0x18) |= 2;
}

void sub_28E700(Prop *prop)
{
    if (prop->unk1A4 > 0) {
        prop->unk1A4 -= dword_4E7944;
        if (prop->unk1A4 < 127) {
            if (prop->unk1A4 < dword_4E8CEC * 0.2f)
                propFree(prop);
            else {
                objSetTint(prop->obj, 15, -1, -1, prop->unk1A4);
                sub_170ED0(prop);
                prop->flags &= ~0x60;
            }
        }
    }
}

/* break a beam off: the piece falls away from the boss. */
void sub_28E770(int index, float heading)
{
    Beam *b = &ARENA->beams[index];
    Vec3 up, pos, rot;
    Prop *prop;
    float *at;
    up.x = 0.0f;
    up.y = 1000.0f;
    up.z = 0.0f;
    pos.x = b->pos.x;
    pos.y = b->pos.y;
    pos.z = b->pos.z;
    rot.x = 0.0f;
    rot.y = heading - b->angle * 57.295776f;
    rot.z = 0.0f;
    sub_EFBD0(32, 23, &b->pos, 0, 0, 0, 0.0f, 1);
    prop = propCreate(index + 1214, &pos, &rot, 0, 0);
    prop->body = sub_16C170(prop, 1);
    sub_172760(prop->body, prop, 3, 25, 1);
    sub_16B790(prop->body, 1, 0xFF);
    sub_16E9B0(prop->body, 10.0f);
    sub_A5CE0(prop, 3, sub_28E6F0);
    prop->state = 1;
    prop->unk1A4 = (int)(dword_4E8CEC * 5.0f);
    sub_A5CE0(prop, 3, sub_28E700);
    pos.x = b->axes[0].x;
    pos.y = b->axes[0].y;
    pos.z = b->axes[0].z;
    up.x = pos.x * -200.0f;
    up.y = 4000.0f;
    up.z = pos.z * -200.0f;
    at = sub_1679D0(prop->body);
    pos.x += at[0];
    pos.y += at[1];
    pos.z += at[2];
    sub_16C710(prop->body, &b->pos, &up);
    if (randomFloat() < 0.3f)
        soundAt(1279, &BOSS_POS, 2.0f);
    FIELD(Prop *, dword_75F5E8 + index * 92, 0x2C30) = prop;
}

static __inline float distanceSq(Vec3 *a, Vec3 *b)
{
    float x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;
    return z * z + y * y + x * x;
}

/* does the shot reach a point that is nearer than what it hit, and pass within the square root of reach of it */
static __inline int passes(Damage *hit, Vec3 *v, float nearest, float reach)
{
    float d = v->z * v->z + v->y * v->y + v->x * v->x;
    if (d < nearest) {
        float along = hit->direction->z * v->z + hit->direction->y * v->y + hit->direction->x * v->x;
        if (along > 0.0f && d - along * along < reach)
            return 1;
    }
    return 0;
}

static __forceinline int isPlayer(Prop *prop)
{
    int i;
    for (i = 0; i < g_numPlayers; i++)
        if (prop == g_players[i].prop)
            return 1;
    return 0;
}

#define OFFSET(to, place, from) { \
    to.x = ((place).x - (from)->x); \
    to.y = ((place).y - (from)->y); \
    to.z = ((place).z - (from)->z); \
}

/* damage from a player: an explosion works on the nearest weapon of the boss, a shot on the one that it passes */
void sub_28F730(Damage *hit)
{
    int i;
    if (!hit->direction || !hit->position)
        return;
    if (!isPlayer(hit->weapon))
        return;
    if (hit->type == 23) {
        if (sub_D6A80() == 4) {
            float best = 3.4028235e38f, d;
            int nearest = 0;
            Vec3 v;
            for (i = 0; i < 3; i++) {
                OFFSET(v, ARENA->beams[i].pos, hit->position)
                d = v.z * v.z + v.y * v.y + v.x * v.x;
                if (d < best) {
                    best = d;
                    nearest = i;
                }
            }
            OFFSET(v, ARENA->side[0], hit->position)
            d = v.z * v.z + v.y * v.y + v.x * v.x;
            if (d < best) {
                best = d;
                nearest = 3;
            }
            OFFSET(v, ARENA->side[1], hit->position)
            d = v.z * v.z + v.y * v.y + v.x * v.x;
            if (d < best)
                nearest = 4;
            if (nearest < 3)
                ARENA->beams[nearest].health -= hit->amount * 0.8f;
            else if (nearest == 3)
                ARENA->sideHealth[0] -= hit->amount * 0.8f;
            else
                ARENA->sideHealth[1] -= hit->amount * 0.8f;
        }
    } else {
        Vec3 v;
        float nearest, d;
        v.x = hit->position->x - ARENA->pos.x;
        v.y = hit->position->y - (ARENA->pos.y + 1.5f);
        v.z = hit->position->z - ARENA->pos.z;
        nearest = v.z * v.z + v.y * v.y + v.x * v.x;
        d = distanceSq(hit->position, &ARENA->unk1D94);
        if (d < nearest)
            nearest = d;
        v.x = (ARENA->beams[0].pos.x + ARENA->unk1DA0.x) * 0.5f - hit->position->x;
        v.y = (ARENA->beams[0].pos.y + ARENA->unk1DA0.y) * 0.5f - hit->position->y;
        v.z = (ARENA->beams[0].pos.z + ARENA->unk1DA0.z) * 0.5f - hit->position->z;
        if (passes(hit, &v, nearest, 1.1f)) {
            ARENA->beams[0].health -= hit->amount;
            return;
        }
        for (i = 1; i < 3; i++) {
            OFFSET(v, ARENA->beams[i].pos, hit->position)
            if (passes(hit, &v, nearest, 0.4f)) {
                ARENA->beams[i].health -= hit->amount;
                return;
            }
        }
        OFFSET(v, ARENA->side[0], hit->position)
        if (passes(hit, &v, nearest, 0.4f)) {
            ARENA->sideHealth[0] -= hit->amount;
            return;
        }
        OFFSET(v, ARENA->side[1], hit->position)
        if (passes(hit, &v, nearest, 0.4f))
            ARENA->sideHealth[1] -= hit->amount;
    }
}

/* keep the players at least 4 away from the boss */
void sub_28FD10(void)
{
    int i;
    for (i = 0; i < g_numPlayers; i++) {
        Vec3 v;
        float d;
        v.x = g_players[i].unk0A8 - BOSS_POS.x;
        v.z = g_players[i].unk0B0 - BOSS_POS.z;
        d = v.x * v.x + v.z * v.z;
        if (d < 16.0f) {
            d = 4.0f / (float)sqrt(d);
            v.x = d * v.x;
            v.z = d * v.z;
            g_players[i].unk0A8 = v.x + BOSS_POS.x;
            g_players[i].unk0B0 = v.z + BOSS_POS.z;
            g_players[i].unk0B4.x = g_players[i].unk0A8;
            g_players[i].unk0B4.z = g_players[i].unk0B0;
        }
    }
}

/* turn the beams, cut their rays where they touch something, and fire at the target once a beam has touched it.
   NONMATCHING: one instruction: `fadd [esi + eax]` for the spin, ours `[eax + esi]` (40 forms). way is an array because the slots of the original put both numbers
   where pos lies later. Differential test: INCOMPLETE (seeds 1, 77 and 5303), instruction limit,
   56% to 58% executed, no run different */
void sub_28E9E0(Prop *boss)
{
    Chr *chr = boss->chr;
    Vec3 v;
    int i, j, hits;
    float to, now;
    sub_2AD370(ARENA->drops);
    for (i = 0; i < 3; i++) {
        int bit = 1 << i;
        if (ARENA->parts & bit) {
            float length;
            if (ARENA->beams[i].count > 1) {
                float way[2];       /* cosine and sine of the spread */
                ARENA->beams[i].spin += 0.05f;
                way[0] = (float)cos(ARENA->beams[i].spread);
                way[1] = (float)sin(ARENA->beams[i].spread);
                for (j = 0; j < ARENA->beams[i].count; j++) {
                    float a, x, y;
                    ARENA->beams[i].rays[j].d = 18.0f;
                    a = (j * 120.0f) * 0.017453292f + ARENA->beams[i].spin;
                    x = (float)cos(a) * way[1];
                    y = (float)sin(a) * way[1];
                    ARENA->beams[i].rays[j].normal.x = way[0] * ARENA->beams[i].axes[2].x + x * ARENA->beams[i].axes[1].x + y * ARENA->beams[i].axes[0].x;
                    ARENA->beams[i].rays[j].normal.y = way[0] * ARENA->beams[i].axes[2].y + x * ARENA->beams[i].axes[1].y + y * ARENA->beams[i].axes[0].y;
                    ARENA->beams[i].rays[j].normal.z = way[0] * ARENA->beams[i].axes[2].z + x * ARENA->beams[i].axes[1].z + y * ARENA->beams[i].axes[0].z;
                    length = sub_2AD3D0(ARENA->floor.blocks, &ARENA->floor.room, &ARENA->beams[i].pos, &ARENA->beams[i].rays[j]);
                    if (ARENA->beams[i].rays[j].d > length)
                        ARENA->beams[i].rays[j].d = length;
                }
            } else {
                ARENA->beams[i].rays->d = 18.0f;
                ARENA->beams[i].rays->normal.x = ARENA->beams[i].axes[2].x;
                ARENA->beams[i].rays->normal.y = ARENA->beams[i].axes[2].y;
                ARENA->beams[i].rays->normal.z = ARENA->beams[i].axes[2].z;
                length = sub_2AD3D0(ARENA->floor.blocks, &ARENA->floor.room, &ARENA->beams[i].pos, ARENA->beams[i].rays);
                if (ARENA->beams[i].rays->d > length)
                    ARENA->beams[i].rays->d = length;
            }
            if (ARENA->beams[i].health < 0.0f) {
                float heading = i == 0 ? -90.0f : i == 2 ? -180.0f : 0.0f;
                ARENA->parts &= ~bit;
                sub_28E770(i, heading);
            }
        }
    }
    if (!ARENA->found) {
        for (i = 0; i < 3; i++) {
            if ((ARENA->parts & (1 << i)) && (ARENA->aimed & (1 << i))) {
                if (ARENA->beams[i].rising == 1) {
                    ARENA->beams[i].angle += 0.01f;
                    if (ARENA->beams[i].angle > ARENA->beams[i].maxAngle)
                        ARENA->beams[i].rising = 0;
                } else {
                    ARENA->beams[i].angle -= 0.01f;
                    if (ARENA->beams[i].angle < ARENA->beams[i].minAngle)
                        ARENA->beams[i].rising = 1;
                }
                if (ARENA->beams[i].spread < 0.2617994f)
                    ARENA->beams[i].spread += 0.01f;
                if (sub_28E530(i) == 1) {
                    if (!ARENA->found)
                        playSound(1275, 1.0f);
                    ARENA->foundTime = 90;
                    ARENA->found = 1;
                }
            }
        }
    } else {
        for (i = 0; i < 3; i++) {
            if (ARENA->parts & (1 << i)) {
                float d;
                ARENA->beams[i].time += 1.0f;
                if (ARENA->beams[i].spread > 0.0f)
                    ARENA->beams[i].spread -= 0.01f;
                v.x = ARENA->target.x - ARENA->beams[i].pos.x;
                v.y = ARENA->target.y - ARENA->beams[i].pos.y;
                v.z = ARENA->target.z - ARENA->beams[i].pos.z;
                sub_153CD0(&v, 0, &to);
                sub_153CD0(&ARENA->beams[i].axes[2], 0, &now);
                d = to - now;
                if (d > 180.0f)
                    d -= 360.0f;
                else if (d < -180.0f)
                    d += 360.0f;
                d = d * 0.017453292f + ARENA->beams[i].angle;
                if (d < ARENA->beams[i].angle) {
                    ARENA->beams[i].rising = 0;
                    ARENA->beams[i].angle -= 0.05f;
                    if (ARENA->beams[i].angle < d)
                        ARENA->beams[i].angle = d;
                } else if (d > ARENA->beams[i].angle) {
                    ARENA->beams[i].rising = 1;
                    ARENA->beams[i].angle += 0.05f;
                    if (ARENA->beams[i].angle > d)
                        ARENA->beams[i].angle = d;
                }
                if (ARENA->beams[i].angle > ARENA->beams[i].maxAngle)
                    ARENA->beams[i].angle = ARENA->beams[i].maxAngle;
                else if (ARENA->beams[i].angle < ARENA->beams[i].minAngle)
                    ARENA->beams[i].angle = ARENA->beams[i].minAngle;
            }
        }
    }
    if (ARENA->recoil < 0.0f)
        ARENA->recoil += 0.02f;
    if (ARENA->beams[0].time > 16.0f) {
        sub_DFEC0(0, 0, 2.0f, -1, &ARENA->beams[0].pos, &ARENA->beams[0].axes[2], -1);
        soundFrom(3186, &ARENA->beams[0].pos);
        sub_EA9C0(10, &ARENA->beams[0].pos, &ARENA->beams[0].axes[2], 0.6f, boss, 0, 6, 0, boss->roomNum, 0x2010000A, 12, 0.1f);
        ARENA->recoil = -0.5f;
        ARENA->beams[0].time = 0.0f;
    }
    if (ARENA->beams[1].time > 7.0f) {
        Vec3 pos;
        pos.x = ARENA->beams[1].axes[2].x * 2.0f + ARENA->beams[1].pos.x;
        pos.y = ARENA->beams[1].axes[2].y * 2.0f + ARENA->beams[1].pos.y;
        pos.z = ARENA->beams[1].axes[2].z * 2.0f + ARENA->beams[1].pos.z;
        soundFrom(3187, &pos);
        sub_DFEC0(0, 0, 1.0f, -1, &ARENA->beams[1].pos, &ARENA->beams[1].axes[2], -1);
        sub_EA9C0(4, &pos, &ARENA->beams[1].axes[2], 0.6f, boss, chr, 2, 0, boss->roomNum, 0x2010000A, 5, 0.1f);
        ARENA->beams[1].time = 0.0f;
    }
    if (ARENA->beams[2].time > 7.0f) {
        Vec3 pos;
        pos.x = ARENA->beams[2].axes[2].x * 2.0f + ARENA->beams[2].pos.x;
        pos.y = ARENA->beams[2].axes[2].y * 2.0f + ARENA->beams[2].pos.y;
        pos.z = ARENA->beams[2].axes[2].z * 2.0f + ARENA->beams[2].pos.z;
        soundFrom(3187, &pos);
        sub_DFEC0(0, 0, 1.0f, -1, &ARENA->beams[2].pos, &ARENA->beams[2].axes[2], -1);
        sub_EA9C0(4, &pos, &ARENA->beams[2].axes[2], 0.6f, boss, chr, 2, 0, boss->roomNum, 0x2010000A, 5, 0.1f);
        ARENA->beams[2].time = 0.0f;
    }
    hits = 0;
    for (i = 0; i < 3; i++)
        if (ARENA->parts & (1 << i))
            hits += sub_28E530(i);
    if (!hits) {
        ARENA->foundTime--;
        if (ARENA->foundTime < 0)
            ARENA->found = 0;
    } else
        ARENA->foundTime = 90;
}

/* shake the view of a player near a pillar that stands */
void sub_28F440(int player, Vec3 *pos)
{
    int i;
    for (i = 0; i < 8; i++) {
        if (PILLARS[i].state == 5) {
            float dx = PILLARS[i].target[3].x - pos->x;
            float dz = PILLARS[i].target[3].z - pos->z;
            float d = dx * dx + dz * dz;
            if (d < 64.0f) {
                float amount = (64.0f - d) * (1.0f / 64.0f);
                playerSetShake(&g_players[player], amount * 0.5f, amount, amount * 0.2f);
                g_players[player].unkFBC = 2.75f;
                g_players[player].unkFC0 = amount > 0.9f ? 0.9f : amount;
            }
        }
    }
}

/* move the pillars, and hurt the players they push */
void sub_28F560(Prop *boss)
{
    int i;
    sub_2AA6A0(PILLARS, dword_75F5E8 + 0xF10, &BOSS_POS, dword_75F5E8 + 0xEE8);
    for (i = 0; i < g_numPlayers; i++) {
        Prop *prop = g_players[i].prop;
        Vec3 push;
        if (sub_2AA4A0(PILLARS, &prop->pos, &push) == 1) {
            Damage hit;
            sub_B91F0(&hit);
            hit.target = prop;
            hit.position = &prop->pos;
            hit.unk48 = 0;
            hit.unk24 = 0;
            hit.weapon = hit.attacker = boss;
            hit.unk34 = 50.0f;
            hit.direction = &push;
            hit.type = 36;
            F32(&hit, 0x4C) = 0.75f;
            F32(&hit, 0x50) = 2.0f;
            hit.amount = 0.2f;
            sub_BB6C0(&hit);
            if (randomFloat() < 0.15f)
                soundAt(1277, &BOSS_POS, 2.0f);
        }
        sub_28F440(i, &prop->pos);
    }
}

/* the middle of the second box of a part of the model, in the world. A macro: the original reads the arena's address again each time */
#define PART_MIDDLE(out, part, number) { \
    Vec3 *box; \
    part = (RoomMesh *)boss->obj->model + (number - boss->obj->model->numParts); \
    box = part->box2; \
    (out).x = box[1].x - box[0].x; \
    (out).y = box[1].y - box[0].y; \
    (out).z = box[1].z - box[0].z; \
    (out).x = (out).x * 0.5f + box[0].x; \
    (out).y = (out).y * 0.5f + box[0].y; \
    (out).z = (out).z * 0.5f + box[0].z; \
    matTransformPoint(boss->obj->mtx + part->matrix * 16, &(out)); \
    matTransformPoint(&m, &(out)); \
}

#define COPY_AXIS(out, from) { \
    (out).x = (from)[0]; \
    (out).y = (from)[1]; \
    (out).z = (from)[2]; \
}

/* a quarter turn has been played: turn the boss itself */
#define APPLY_TURN() { \
    if (ARENA->turned == -1) { \
        boss->heading -= 90.0f; \
        boss->unk0C4 -= 90.0f; \
        ARENA->turned = 0; \
    } else if (ARENA->turned == 1) { \
        boss->heading += 90.0f; \
        boss->unk0C4 += 90.0f; \
        ARENA->turned = 0; \
    } \
}

/* walk or turn faster and faster */
#define SPEED_UP(speed, gain, limit) { \
    if (ARENA->speed < limit) { \
        ARENA->speed += ARENA->gain * ARENA->gain * 0.02f; \
        if (ARENA->gain < 1.0f) \
            ARENA->gain += 0.01f; \
        sub_58670(boss->obj, ARENA->speed); \
    } \
}

#define START_TURN() { \
    ARENA->turnSpeed = 1.0f; \
    ARENA->turnGain = 0.0f; \
    SET_STATE(6) \
}

#define START_WALK() { \
    ARENA->walkGain = 0.02f; \
    ARENA->walkSpeed = 1.2f; \
    sub_5F460(boss, 2063, 0.0f, ARENA->walkSpeed); \
    SET_STATE(8) \
}

#define STOP_WALK() { \
    sub_5F460(boss, 2064, 0.0f, 1.2f); \
    SET_STATE(ARENA->mode) \
    ARENA->modeTime = 0.0f; \
}

#define CHARGE(field, limit) { \
    if (ARENA->field < limit) { \
        ARENA->field += limit * 0.01f; \
        if (ARENA->field > limit) \
            ARENA->field = limit; \
    } \
}

static __forceinline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

#define SET_STATE(next) { \
    if ((next) != chr->state) { \
        chr->prevState = chr->state; \
        chr->state = (next); \
        chr->stateTime = 0.0f; \
        chr->nextState = chr->state; \
    } \
}

static __forceinline void setState(Chr *chr, int state)
{
    SET_STATE(state)
}

/* the boss: keeps its weapons in place, and walks from cell to cell, fires or raises pillars by its state.
   NONMATCHING: 1,971 of 1,980 instructions. Four stand one or two places off, one sum in state 10 is made in another register.
   Differential test: INCOMPLETE (seeds 1, 77 and 5303), no run conclusive (instruction limit) */
void sub_28FE30(Prop *boss)
{
    Chr *chr = boss->chr;
    Prop *player;
    Mtx m, turned;
    RoomMesh *part;
    int broken, bone, direction;
    Vec3 side0, side1, muzzle0, muzzle1, aim0, aim1;
    sub_15E120(chr, 1);
    takeNextState(chr);
    side0.x = -0.2f;
    side0.y = -0.6f;
    side0.z = -1.25f;
    side1.x = -0.2f;
    side1.y = -0.6f;
    side1.z = 1.25f;
    muzzle0.x = -0.8f;
    muzzle0.y = 0.1f;
    muzzle0.z = -1.6f;
    muzzle1.x = -0.8f;
    muzzle1.y = 0.1f;
    muzzle1.z = 1.6f;
    aim0.x = -1.5f;
    aim0.y = 0.5f;
    aim0.z = -2.5f;
    aim1.x = -1.5f;
    aim1.y = 0.5f;
    aim1.z = 2.5f;
    player = g_players[0].prop;
    chr->unkB3C = 0.0f;
    chr->flags28 |= 0x4000;
    ARENA->target.x = player->pos.x;
    ARENA->target.y = player->pos.y;
    broken = 0;
    ARENA->target.z = player->pos.z;
    sub_A14B0(&m, boss, 1, 0);
    ARENA->pos.x = boss->pos.x;
    ARENA->pos.y = boss->pos.y;
    ARENA->pos.z = boss->pos.z;
    PART_MIDDLE(ARENA->unk1D94, part, 4)
    ARENA->centre.x = (boss->pos.x - ARENA->unk1D94.x) * 0.3f + ARENA->unk1D94.x;
    ARENA->centre.y = (boss->pos.y - ARENA->unk1D94.y) * 0.3f + ARENA->unk1D94.y;
    ARENA->centre.z = (boss->pos.z - ARENA->unk1D94.z) * 0.3f + ARENA->unk1D94.z;
    sub_2A9D00(&ARENA->floor, player->pos.x, player->pos.z, ARENA->centre.x, ARENA->centre.z);
    sub_28FD10();
    ARENA->unk1D94.y -= 2.0f;
    if (!ARENA->turned) {
        float c, s;
        PART_MIDDLE(ARENA->unk1DA0, part, 5)
        PART_MIDDLE(ARENA->beams[0].pos, part, 7)
        matMul(&turned, boss->obj->mtx + part->matrix * 16, &m);
        COPY_AXIS(ARENA->beams[0].axes[0], turned.m[2])
        COPY_AXIS(ARENA->beams[0].axes[1], turned.m[1])
        COPY_AXIS(ARENA->beams[0].axes[2], turned.m[0])
        PART_MIDDLE(ARENA->beams[1].pos, part, 8)
        matMul(&turned, boss->obj->mtx + 6 * 16, &m);
        COPY_AXIS(ARENA->beams[1].axes[0], turned.m[1])
        COPY_AXIS(ARENA->beams[1].axes[1], turned.m[0])
        c = (float)cos(-40.0f * 3.1415927f / 180.0);
        s = (float)sin(-40.0f * 3.1415927f / 180.0);
        ARENA->beams[1].axes[2].x = c * turned.m[2][0] - s * turned.m[2][2];
        ARENA->beams[1].axes[2].y = turned.m[2][1];
        ARENA->beams[1].axes[2].z = (s * turned.m[2][0]) + c * turned.m[2][2];
        PART_MIDDLE(ARENA->beams[2].pos, part, 10)
        matMul(&turned, boss->obj->mtx + 8 * 16, &m);
        COPY_AXIS(ARENA->beams[2].axes[0], turned.m[1])
        COPY_AXIS(ARENA->beams[2].axes[1], turned.m[0])
        COPY_AXIS(ARENA->beams[2].axes[2], turned.m[2])
        c = (float)cos(-140.0f * 3.1415927f / 180.0);
        s = (float)sin(-140.0f * 3.1415927f / 180.0);
        ARENA->beams[2].axes[2].x = c * turned.m[2][0] - s * turned.m[2][2];
        ARENA->beams[2].axes[2].y = turned.m[2][1];
        ARENA->beams[2].axes[2].z = (s * turned.m[2][0]) + c * turned.m[2][2];
        bone = ((RoomMesh *)boss->obj->model - boss->obj->model->numParts)[4].matrix;
        matTransformPoint((Mtx *)boss->obj->mtx + bone, &side1);
        matTransformPoint(&m, &side1);
        matTransformPoint((Mtx *)boss->obj->mtx + bone, &side0);
        matTransformPoint(&m, &side0);
        matTransformPoint((Mtx *)boss->obj->mtx + bone, &muzzle1);
        matTransformPoint(&m, &muzzle1);
        matTransformPoint((Mtx *)boss->obj->mtx + bone, &muzzle0);
        matTransformPoint(&m, &muzzle0);
        matTransformPoint((Mtx *)boss->obj->mtx + bone, &aim1);
        matTransformPoint(&m, &aim1);
        matTransformPoint((Mtx *)boss->obj->mtx + bone, &aim0);
        matTransformPoint(&m, &aim0);
        ARENA->side[1].x = side1.x;
        ARENA->side[1].y = side1.y;
        ARENA->side[1].z = side1.z;
        ARENA->side[0].x = side0.x;
        ARENA->side[0].y = side0.y;
        ARENA->side[0].z = side0.z;
        ARENA->sidePos[1].x = muzzle1.x;
        ARENA->sidePos[1].y = muzzle1.y;
        ARENA->sidePos[1].z = muzzle1.z;
        ARENA->sidePos[0].x = muzzle0.x;
        ARENA->sidePos[0].y = muzzle0.y;
        ARENA->sidePos[0].z = muzzle0.z;
        ARENA->sideDir[1].x = aim1.x - muzzle1.x;
        ARENA->sideDir[1].y = aim1.y - muzzle1.y;
        ARENA->sideDir[1].z = aim1.z - muzzle1.z;
        ARENA->sideDir[0].x = aim0.x - muzzle0.x;
        ARENA->sideDir[0].y = aim0.y - muzzle0.y;
        ARENA->sideDir[0].z = aim0.z - muzzle0.z;
    }
    sub_28F560(boss);
    sub_28DD50(boss);
    sub_28E9E0(boss);
    if (chr->state > 3)
        sub_2A85C0(86.4f);
    sub_28E650();
    if (ARENA->aimed) {
        boss->health = ARENA->unk1DC4;
        if (ARENA->parts & 1)
            boss->health += ARENA->beams[0].health;
        else
            broken |= 1;
        if (ARENA->parts & 2)
            boss->health += ARENA->beams[1].health;
        else
            broken |= 2;
        if (ARENA->parts & 4)
            boss->health += ARENA->beams[2].health;
        else
            broken |= 4;
        if (ARENA->parts & 8)
            boss->health += ARENA->sideHealth[0];
        else
            broken |= 8;
        if (ARENA->parts & 0x20)
            boss->health += ARENA->sideHealth[1];
        else
            broken |= 0x10;
    }
    sub_2A7D60(&ARENA->beams[0].pos, &ARENA->beams[1].pos, &ARENA->beams[2].pos, &ARENA->side[0], &ARENA->side[1], 100.0f, broken);
    boss->flags09C &= ~0x4000000;
    ARENA->modeTime += (1.0f / dword_4E8CEC) * dword_4E7948;
    switch (chr->state) {
    case 0:
        chr->unk9E0 = 5.0f;
        F32(chr, 0x9DC) = 1.5f;
        chr->flags28 |= 0x4000000;
        boss->pos.x = 310.0f;
        boss->heading = boss->unk0C4 = -90.0f;
        ARENA->active = 1;
        ARENA->wanted = 1;
        ARENA->facing = 1;
        ARENA->turns = 0;
        ARENA->turned = 0;
        ARENA->time = 0.0f;
        ARENA->aimed = 0;
        sub_2A9D00(&ARENA->floor, player->pos.x, player->pos.z, boss->pos.x, boss->pos.z);
        boss->pos.x = ARENA->floor.cells[ARENA->floor.playerPos.row][ARENA->floor.playerPos.col].x;
        boss->pos.z = ARENA->floor.cells[ARENA->floor.playerPos.row][ARENA->floor.playerPos.col].z;
        ARENA->active = 1;
        sub_2A62F0(0.0f, 0.0f, 0.0f, texGetId(771), 1.0f);
        sub_2A8380(texGetId(771));
        sub_9E720(boss, sub_28F730);
        sub_A5CE0(boss, 2, sub_28DA10);
        sub_A5CE0(boss, 4, 0);
        boss->health = ARENA->unk1DC4 + ARENA->beams[0].health + ARENA->beams[1].health + ARENA->beams[2].health + ARENA->sideHealth[0]
                       + ARENA->sideHealth[1];
        boss->maxHealth = 110.0f;
        dword_7B0C7C->target = boss;
        boss->unk268 = messageAlloc();
        sub_12C830(boss->unk268, boss);
        if (g_players[0].state == 256)
            setState(chr, 2);
        else
            setState(chr, 1);
        dword_53A3C8[chr->type48].unk24 = 3.0f;
        break;
    case 1:
        if (g_players[0].state == 256)
            SET_STATE(2)
        break;
    case 2:
        ARENA->time += (1.0f / dword_4E8CEC) * dword_4E7948;
        if (ARENA->aimed & 8)
            CHARGE(sideHealth[0], 20.0f)
        if (ARENA->aimed & 0x20)
            CHARGE(sideHealth[1], 20.0f)
        if (ARENA->aimed & 2)
            CHARGE(beams[1].health, 20.0f)
        if (ARENA->aimed & 4)
            CHARGE(beams[2].health, 20.0f)
        if (ARENA->aimed & 1)
            CHARGE(beams[0].health, 30.0f)
        if (g_players[0].state != 256) {
            ARENA->aimed = 0x2F;
            sub_21910(1279, 2.0f, &boss->pos);
            SET_STATE(4)
            ARENA->time = 1.0f;
            ARENA->found = 0;
            ARENA->beams[0].health = 30.0f;
            ARENA->beams[1].health = 20.0f;
            ARENA->beams[2].health = 20.0f;
            ARENA->sideHealth[0] = 20.0f;
            ARENA->sideHealth[1] = 20.0f;
        } else if (ARENA->time > 14.0f) {
            sub_5F460(boss, 2065, 0.0f, 1.0f);
            sub_21910(1279, 2.0f, &boss->pos);
            SET_STATE(3)
            ARENA->time = 0.0f;
        }
        break;
    case 3:
        if (sub_59DD0(boss->obj)) {
            ARENA->time += (1.0f / dword_4E8CEC) * dword_4E7948;
            if (ARENA->time > 1.0f) {
                ARENA->beams[0].health = 30.0f;
                ARENA->beams[1].health = 20.0f;
                ARENA->beams[2].health = 20.0f;
                ARENA->sideHealth[0] = 20.0f;
                ARENA->sideHealth[1] = 20.0f;
                ARENA->found = 0;
                SET_STATE(4)
            }
        }
        break;
    case 4:
        direction = sub_2A9E10(&ARENA->floor.bossPos, &ARENA->floor.playerPos);
        ARENA->aimed = 0x2F;
        if (ARENA->found)
            break;
        if (ARENA->modeTime > 4.0f || direction == -1 || randomFloat() < 0.33f || (ARENA->mode == 11 && ARENA->tries > 0)) {
            if (ARENA->mode == 10)
                ARENA->tries++;
            else {
                ARENA->tries = 0;
                ARENA->mode = 10;
            }
            SET_STATE(5)
        } else {
            if (ARENA->mode == 11)
                ARENA->tries++;
            else {
                ARENA->tries = 0;
                ARENA->mode = 11;
            }
            if (direction != ARENA->facing) {
                ARENA->wanted = direction;
                START_TURN()
            } else {
                sub_5F460(boss, 2067, 0.0f, 1.0f);
                SET_STATE(11)
            }
        }
        break;
    case 5:
        ARENA->wanted = sub_2A9E60(ARENA->floor.cells, &ARENA->floor.bossPos, &ARENA->floor.playerPos, ARENA->way, &ARENA->wayCell, &dword_78B1E4, 0);
        if (ARENA->wanted == -1)
            SET_STATE(10)
        else if (ARENA->wanted == -2)
            SET_STATE(4)
        else if (ARENA->wanted != ARENA->facing)
            START_TURN()
        else
            START_WALK()
        break;
    case 6:
        ARENA->turns = ARENA->wanted - ARENA->facing;
        if (ARENA->turns == 3)
            ARENA->turns = -1;
        else if (ARENA->turns == -3)
            ARENA->turns = 1;
        ARENA->facing = ARENA->wanted;
        APPLY_TURN()
        if (ARENA->turns > 0) {
            ARENA->turns--;
            sub_5F460(boss, 2066, 1.3f, ARENA->turnSpeed);
        } else {
            ARENA->turns++;
            sub_5F460(boss, 2068, 1.3f, ARENA->turnSpeed);
        }
        SET_STATE(7)
        break;
    case 7:
        APPLY_TURN()
        SPEED_UP(turnSpeed, turnGain, 1.4f)
        if (sub_59DD0(boss->obj)) {
            ARENA->turned = modelIsPlaying(boss, 2066) ? -1 : 1;
            if (ARENA->turns > 0) {
                sub_5F460(boss, 2066, 0.0f, ARENA->turnSpeed);
                ARENA->turned = -1;
                ARENA->turns--;
            } else if (ARENA->turns < 0) {
                sub_5F460(boss, 2068, 0.0f, ARENA->turnSpeed);
                ARENA->turned = 1;
                ARENA->turns++;
            } else if (ARENA->mode == 10 || ARENA->mode == 15 || ARENA->mode == 14)
                START_WALK()
            else {
                sub_5F460(boss, 2067, 0.0f, 1.0f);
                SET_STATE(ARENA->mode)
            }
        } else
            ARENA->turned = 0;
        break;
    case 8:
        APPLY_TURN()
        SPEED_UP(walkSpeed, walkGain, 1.75f)
        if (sub_59DD0(boss->obj)) {
            if (ARENA->wanted == 0 || ARENA->wanted == 2)
                dword_78B1E4 = absFloat(ARENA->way[1] - ARENA->centre.z);
            else
                dword_78B1E4 = absFloat(ARENA->way[0] - ARENA->centre.x);
            sub_5F460(boss, 2062, 0.0f, ARENA->walkSpeed);
            SET_STATE(9)
            sub_5BA40(boss, 0.0f, 1, chr->size, dword_78B1E4, 0.3f);
        }
        break;
    case 9:
        SPEED_UP(walkSpeed, walkGain, 1.75f)
        if (sub_59DD0(boss->obj)) {
            if (ARENA->wanted == 0) {
                if (ARENA->centre.z > ARENA->way[1] - 1.0f)
                    STOP_WALK()
            } else if (ARENA->wanted == 2) {
                if (ARENA->centre.z < ARENA->way[1] + 1.0f)
                    STOP_WALK()
            } else if (ARENA->wanted == 3) {
                if (ARENA->centre.x > ARENA->way[0] - 1.0f)
                    STOP_WALK()
            } else if (ARENA->wanted == 1) {
                if (ARENA->centre.x < ARENA->way[0] + 1.0f)
                    STOP_WALK()
            }
        }
        break;
    case 10: {
        int rows = ARENA->floor.playerPos.row - ARENA->wayCell.row;
        int columns = ARENA->floor.playerPos.col - ARENA->wayCell.col;
        if (rows > 1 || rows < -1 || columns > 1 || columns < -1) {
            Vec3 dir, at;
            float z;
            dir.x = ARENA->centre.x - boss->pos.x;
            dir.y = 0.0f;
            z = ARENA->centre.z - boss->pos.z;
            dir.z = z;
            at.x = ARENA->centre.x + dir.x;
            at.y = ARENA->centre.y - 1.0f;
            at.z = ARENA->centre.z + z;
            sub_2AB1B0(&ARENA->floor.pillars[ARENA->nextPillar], &ARENA->floor.cells[ARENA->wayCell.row][ARENA->wayCell.col], &at, &dir,
                       ARENA->wayCell.row, ARENA->wayCell.col);
            ARENA->nextPillar++;
            if (ARENA->nextPillar == 8)
                ARENA->nextPillar = 0;
        }
        SET_STATE(4)
        break;
    }
    case 11:
        sub_28DF60(boss);
        if (sub_59DD0(boss->obj))
            SET_STATE(4)
        APPLY_TURN()
        break;
    case 15:
        ARENA->wanted = sub_2A9B70(ARENA->floor.cells, &ARENA->floor.playerPos, ARENA->way, &ARENA->wayCell);
        if (ARENA->wanted == -1) {
            ARENA->wanted = sub_2A9BE0(ARENA->floor.cells, &ARENA->floor.playerPos, ARENA->way, &ARENA->wayCell);
            if (ARENA->wanted == -1) {
                ARENA->mode = 14;
                SET_STATE(14)
            } else if (ARENA->wanted != ARENA->facing)
                START_TURN()
            else
                START_WALK()
        } else if (ARENA->wanted != ARENA->facing)
            START_TURN()
        else
            START_WALK()
        break;
    case 14:
        ARENA->wanted = sub_2A9C40(ARENA->floor.cells, &ARENA->floor.playerPos, ARENA->way, &ARENA->wayCell);
        if (ARENA->wanted == -1) {
            ARENA->wanted = sub_2A9CA0(ARENA->floor.cells, &ARENA->floor.playerPos, ARENA->way, &ARENA->wayCell);
            if (ARENA->wanted == -1) {
                sub_DCB60(1);
                ARENA->mode = 16;
                SET_STATE(16)
            } else
                START_TURN()
        } else
            START_TURN()
        break;
    case 17:
        APPLY_TURN()
        if (sub_59DD0(boss->obj)) {
            ARENA->time += (1.0f / dword_4E8CEC) * dword_4E7948;
            if (ARENA->time > 3.0f) {
                boss->pos.x = 310.49f;
                boss->pos.y = 86.0f;
                boss->pos.z = 80.95f;
                ARENA->pos.x = boss->pos.x;
                ARENA->pos.y = boss->pos.y;
                ARENA->pos.z = boss->pos.z;
                boss->unk0C4 = boss->heading = 270.0f;
                sub_DCB60(0);
                dword_7B0C7C->target = 0;
                SET_STATE(18)
                sub_2275F0(0);
                sub_2AA2E0(ARENA->floor.pillars);
                ARENA->time = 0.0f;
            }
        }
        break;
    }
}

int sub_292430(Prop *prop, int event)
{
    Chr *chr;
    float t;
    int result = 0;
    switch (event) {
    case 1:
        result = -1;
        break;
    case 2:
        chr = prop->chr;
        if (chr->state != 17 && chr->state > 2 && chr->state != 18) {
            t = animSlotGetProgress(prop->obj);
            if (modelIsPlaying(prop, 2066) && t > 0.5f)
                S32(dword_75F5E8, 0x2DF8) = -1;
            else if (modelIsPlaying(prop, 2068) && t > 0.5f)
                S32(dword_75F5E8, 0x2DF8) = 1;
            sub_21910(1279, 2.0f, (Vec3 *)(dword_75F5E8 + 0x1CFC));
            sub_5F460(prop, 2069, 0.0f, 1.0f);
            askState(chr, 17);
            S32(dword_75F5E8, 0x2DF4) = 0;
        }
        result = -1;
        break;
    case 6:
        prop->flags &= ~1;
        break;
    }
    return result;
}
