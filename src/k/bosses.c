/* 0x286380 - 0x294730 and 0x29CE00 - 0x29FE20: the bosses of levels 1 and 17, of the arena with the pillars, and of level 14.
   Shown by the original: these functions were compiled together. sub_286F30 takes its argument in ebx, as only a static function does that is called where it is compiled,
   and its four calls stand in sub_29CEF0 (0x29D4BA, 0x29DCFF, 0x29DF06, 0x29E014): all between the two is one compilation unit. The body of sub_286380 was in sight there:
   sub_289720, between the two, has it written in, and so has sub_286430, which stands with it in front of that stretch.
   Not shown: where the files of the original began and ended (headers, files included in others and a body in a header are possible).
   By the same evidence boss81.cpp (0x294730 - 0x29CCA7) and sub_28B5F0 and sub_28B610 (chrscript28.c) belong to the unit. They stand apart: boss81.cpp is C++ with us, this is C, and which the whole was is open;
   the two others use what chrscript28.c has. In here: the parts in the order of the addresses, inside a part the old order */
#include <string.h>
#include "actors.h"
#include "effects.h"
#include "game.h"
#include "sound.h"
#include "system.h"
#include "weapons.h"
#include "maths.h"
#include "random.h"
#include "cpu.h"
#include "level.h"
#include "rooms.h"
#include <math.h>
#include "embers.h"
#include "floorway.h"
#include "draw.h"
#include "texture.h"
#include "hits.h"
#include "paths.h"
#include "chrcalls.h"
#include "propcalls.h"
#include "animcalls.h"
#include "pillars.h"
#include "physics.h"
#include "model.h"
#include "state.h"
#include "k.h"
#include "../j/chrscript.h"
#include "screen.h"

typedef struct Boss1Rec { Vec3 pos, dir; float unk18; int unk1C; } Boss1Rec;     /* unk18: 3.4028235e38 ends a row */
ASSERT_SIZE(Boss1Rec, 32);

typedef struct Boss1Part {      /* 68 bytes */
    Prop *prop;                 /* 0x00 */
    int   node;                 /* 0x04 index into nodes, the one it flies to */
    Vec3  dir;                  /* 0x08 its last step */
    float rise;                 /* 0x14 */
    float angle;                /* 0x18 degrees around the boss */
    float radius;               /* 0x1C */
    float time;                 /* 0x20 0-1 */
    int   state;                /* 0x24 0 = free */
    int   side;                 /* 0x28 1 or -1 */
    float height;               /* 0x2C */
    float heading;              /* 0x30 */
    int   target;               /* 0x34 which player: a guess */
    Emitter *emitters[2];       /* 0x38 */
    float unk40;                /* 0x40 seconds; strength of the emitters */
} Boss1Part;
ASSERT_SIZE(Boss1Part, 68);

typedef struct Boss1Beam {      /* 40 bytes */
    Vec3  pos, dir;             /* 0x00 */
    Emitter *emitter;           /* 0x18 */
    int   target;               /* 0x1C the player it aims at, 0 or 1 */
    float power;                /* 0x20 */
    int   state;                /* 0x24 0 growing, 1 fires, 2 done */
} Boss1Beam;
ASSERT_SIZE(Boss1Beam, 40);

typedef struct Boss1 {          /* 0x4C7C bytes */
    Boss1Rec recs[500];         /* 0x0000 */
    int   last;                 /* 0x3E80 index of the last record */
    int   unk3E84;
    int   unk3E88;              /* 0x3E88 1: it is drawn */
    Emitter *unk3E8C[2];        /* 0x3E8C at its two muzzles: a guess */
    EmitterDef emitterDef;      /* 0x3E94 of the beam */
    ParticleDef particleDef;    /* 0x3F60 */
    EmitterDef fireDef;         /* 0x3FE4 of what it does in some of its animations: a guess */
    ParticleDef fireParticle;   /* 0x40B0 */
    Emitter *fire;              /* 0x4134 */
    Action *action;             /* 0x4138 the action 'NMME' of the level: the fight starts when it is done */
    Boss1Beam beam;             /* 0x413C */
    Vec3  aim[2];               /* 0x4164 where each player will be: a guess */
    struct { float x, z; } track[2][10]; /* 0x417C the last places of the players */
    int   trackPos[2];          /* 0x421C */
    float turn;                 /* 0x4224 degrees to the player */
    int   attacks, maxAttacks;  /* 0x4228 how many it has made, and after how many it rests */
    int   unk4230;
    int   turnMode;             /* 0x4234 0 stands, 1 follows, 2 and 3 turn to one side */
    float unk4238;              /* 0x4238 */
    float unk423C;              /* 0x423C seconds: the platform sinks after 20, 50 and 80 */
    Vec3  *hits[2];             /* 0x4240 the last two hits of type 33 */
    int   unk4248;
    Vec3  hitDirs[2];           /* 0x424C from the middle of its body to them, 0.05 long */
    Vec3  unk4264;
    Prop *unk4270;
    float health;               /* 0x4274 */
    Vec3  axes[3];              /* 0x4278 for the matrix of its prop, in the order z, y, x */
    Vec3  middle;               /* 0x429C of its body */
    int   thenState, thenAnim;  /* 0x42A8 what follows state 4 */
    Mtx   bones[30];            /* 0x42B0 of its body, for what it carries in unk4BCC */
    Boss1Part parts[6];         /* 0x4A30 */
    float unk4BC8;
    Prop *unk4BCC;
    Prop *unk4BD0;              /* 0x4BD0 itself */
    Prop *rider;                /* 0x4BD4 carried 2.75 above it: a guess */
    Prop *unk4BD8, *unk4BDC;
    int   riderState;           /* 0x4BE0 2: carried */
    int   state;                /* 0x4BE4 */
    int   unk4BE8;
    float height;               /* 0x4BEC added in state 5 */
    int   nodes[13];            /* 0x4BF0 path nodes its parts fly along */
    int   smoke;                /* 0x4C24 of its parts, sub_378400: a guess */
    PropLight light;            /* 0x4C28 for Prop.light */
} Boss1;
ASSERT_SIZE(Boss1, 0x4C7C);
ASSERT_OFFSET(Boss1, rider, 0x4BD4);
ASSERT_OFFSET(Boss1, aim, 0x4164);
ASSERT_OFFSET(Boss1, turn, 0x4224);
ASSERT_OFFSET(Boss1, parts, 0x4A30);
ASSERT_OFFSET(Boss1, light, 0x4C28);

extern Boss1 *dword_78B1EC;


void sub_287860(void);
int  sub_286D30(Prop *prop, int event, Damage *hit);
void sub_28B780(Chr *chr);
void sub_2A65F0(int size);
void sub_2A7090(float *mtx, float *root, Vec3 *hit0, Vec3 *hit1, Vec3 *dir0, Vec3 *dir1, int on);
int  sub_21AA0(int sound, int delay, float range, float, float volume, Vec3 *pos);
void sub_212160(int);

void sub_1D5E70(int *handle, Vec3 *pos, int c, float size);
void sub_2A6650(float *mtx, float *root, Vec3 *pos, int how);

extern int dword_5208B8[8];     /* the attacks it goes through, 8 */
extern float dword_78B1E0;

#define SQ(x) ((x) * (x))

static __inline float absFloat(float x)
{
    int bits = *(int *)&x & 0x7FFFFFFF;
    return *(float *)&bits;
}

static __forceinline float wrapDegrees(float x)
{
    while (x <= -180.0f)
        x += 360.0f;
    while (x > 180.0f)
        x -= 360.0f;
    return x;
}

static __forceinline void findPart(int i, int name)
{
    if (!dword_78B1EC->parts[i].prop) {
        dword_78B1EC->parts[i].prop = sub_15BA10(name);
        if (dword_78B1EC->parts[i].prop)
            dword_78B1EC->parts[i].prop->flags &= ~1;
    }
}

/* 0-360 degrees, 0 along z */
static __forceinline float headingOf(float x, float z)
{
    float a;
    if (x >= 0.0f && x < 0.001f)
        return 180.0f;
    if (x < 0.0f && x > -0.001f)
        return 0.0f;
    a = (float)atan2(x, z) * 57.295776f;
    if (a < 0.0f)
        a += 360.0f;
    return a;
}

static __forceinline float sinTurn(float x)
{
    x *= 325.94931f;
    return dword_7A38A0[(int)(x + 0.5f) & 0x7FF];
}

/* moves the records on, and lets those that fall below a depth bounce: for level 1 */
void sub_288030(void)
{
    Boss1 *boss = dword_78B1EC;
    int i;

    dword_78B1EC->unk3E84 = 0;
    for (i = 0; i < 500; i++) {
        Boss1Rec *rec = &boss->recs[i];
        if (rec->unk18 < 1.0f) {
            rec->unk18 += (1.0f / dword_4E8CEC) * dword_4E7944 * 0.9f;
            rec->pos.x += (1.0f / dword_4E8CEC) * dword_4E7944 * rec->dir.x;
            rec->pos.y += (1.0f / dword_4E8CEC) * dword_4E7944 * rec->dir.y;
            rec->pos.z += (1.0f / dword_4E8CEC) * dword_4E7944 * rec->dir.z;
            if (rec->unk18 > 0.75f)
                rec->dir.y += (1.0f / dword_4E8CEC) * dword_4E7944;
            if (rec->dir.y < 0.0f && rec->pos.y < -0.4f) {
                float length = (float)sqrt((rec->dir.x * rec->dir.x) + (rec->dir.y * rec->dir.y) + (rec->dir.z * rec->dir.z));
                float scale;
                rec->dir.y *= -0.1f;
                scale = divSqrt(length, (rec->dir.x * rec->dir.x) + (rec->dir.y * rec->dir.y) + (rec->dir.z * rec->dir.z));
                rec->dir.x *= scale;
                rec->dir.y *= scale;
                rec->dir.z *= scale;
            }
            dword_78B1EC->unk3E84++;
        } else
            rec->unk18 = 3.4028235e38f;
    }
}

/* the nearest of its path nodes, as a place in Boss1.nodes */
int sub_288230(Vec3 *pos)
{
    float best = 3.4028235e38f;
    int result = 0;
    int i;
    for (i = 0; i < 13; i++) {
        int number = dword_78B1EC->nodes[i];
        float z = g_pathNodes[number].pos.z - pos->z;
        float y = g_pathNodes[number].pos.y - pos->y;
        float x = g_pathNodes[number].pos.x - pos->x;
        float distance = x * x + y * y + z * z;
        if (distance < best) {
            best = distance;
            result = i;
        }
    }
    return result;
}

/* the same as sub_288030 for level 17: they go faster at first, bounce off the floor at their node and off four posts, and feed the parts they come near. */
void sub_288540(void)
{
    Boss1 *boss;
    Vec3 posts[4];
    int i;

    posts[0].x = -11.9f;
    posts[0].y = -91.0f;
    posts[0].z = 62.0f;
    posts[1].x = -18.5f;
    posts[1].y = -87.4f;
    posts[1].z = 54.64f;
    posts[2].x = -10.5f;
    posts[2].y = -92.0f;
    posts[2].z = 46.3f;
    posts[3].x = -4.26f;
    posts[3].y = -90.5f;
    posts[3].z = 55.4f;
    boss = dword_78B1EC;
    dword_78B1EC->unk3E84 = 0;
    for (i = 0; i < 500; i++) {
        Boss1Rec *rec = &boss->recs[i];
        if (rec->unk18 < 1.0f) {
            int j;
            float speed;
            rec->unk18 += (1.0f / dword_4E8CEC) * dword_4E7944 * 0.8f;
            speed = (1.0f - rec->unk18) * 4.0f + 8.0f;
            rec->pos.x += speed * (1.0f / dword_4E8CEC) * dword_4E7944 * rec->dir.x;
            speed = (1.0f - rec->unk18) * 4.0f + 8.0f;
            rec->pos.y += (((1.0f / dword_4E8CEC) * dword_4E7944) * speed) * rec->dir.y;
            rec->pos.z += (((1.0f / dword_4E8CEC) * dword_4E7944) * speed) * rec->dir.z;
            if (rec->unk18 > 0.75f)
                rec->dir.y += (1.0f / dword_4E8CEC) * dword_4E7944;
            if (rec->dir.y < 0.0f && g_pathNodes[dword_78B1EC->nodes[rec->unk1C]].pos.y > rec->pos.y) {
                float scale;
                rec->dir.y *= -0.05f;
                scale = divSqrt(1.0f, ((rec->dir.x * rec->dir.x) + (rec->dir.z * rec->dir.z)) + (rec->dir.y * rec->dir.y));
                rec->dir.x *= scale;
                rec->dir.y *= scale;
                rec->dir.z *= scale;
            }
            for (j = 0; j < 4; j++) {
                float x = rec->pos.x - posts[j].x;
                float z = rec->pos.z - posts[j].z;
                float distance = z * z + x * x;
                if (distance < 2.0f) {
                    FloorWay back;
                    float along;
                    rec->unk18 += 0.1f;
                    distance = 1.0f / (float)sqrt(distance);
                    x = distance * x;
                    z = distance * z;
                    rec->pos.x = x * 2.0f + posts[j].x;
                    rec->pos.z = z * 2.0f + posts[j].z;
                    back.x = 0.0f - rec->dir.x;
                    back.z = 0.0f - rec->dir.z;
                    distance = 1.0f / (float)sqrt((back.x * back.x) + (back.z * back.z));
                    back.x *= distance;
                    back.z *= distance;
                    along = (back.z * z + back.x * x) * 2.0f;
                    back.x = along * x - back.x;
                    back.z = along * z - back.z;
                    rec->dir.x = back.x;
                    rec->dir.z = back.z;
                    break;
                }
            }
            dword_78B1EC->unk3E84++;
        } else
            rec->unk18 = 3.4028235e38f;
    }
    for (i = 0; i < 6; i++) {
        Prop *prop = dword_78B1EC->parts[i].prop;
        if (prop) {
            FloorWay way;
            float a;

            way.x = prop->pos.x - dword_78B1EC->unk4BD0->pos.x;
            way.z = prop->pos.z - dword_78B1EC->unk4BD0->pos.z;
            a = headingOf(way.x, way.z);
            a = wrapDegrees(a - dword_78B1EC->unk4BD0->heading);
            if (absFloat(a) < 30.0f) {
                int j;

                for (j = 0; j < 500; j++) {
                    if (boss->recs[j].unk18 < 1.0f) {
                        float dx = prop->pos.x - boss->recs[j].pos.x;
                        float dz = prop->pos.z - boss->recs[j].pos.z;
                        float square = dx * dx + dz * dz;

                        if (square < 1.0f) {
                            dword_78B1EC->parts[i].unk40 = 5.0f;
                            break;
                        }
                    }
                }
            }
        }
    }
}

/* adds a point to the row of records, or ends the row */
void sub_288AB0(Vec3 *pos, Vec3 *dir, int on, int kind)
{
    Boss1 *boss = dword_78B1EC;
    if (on) {
        Boss1Rec *rec;
        int last;
        boss->last = (boss->last + 1) % 500;
        last = dword_78B1EC->last;
        rec = &boss->recs[last];
        rec->pos.x = pos->x;
        rec->pos.y = pos->y;
        rec->pos.z = pos->z;
        rec->dir.x = dir->x;
        rec->dir.y = dir->y;
        rec->dir.z = dir->z;
        rec->unk1C = kind;
        rec->unk18 = 0.0f;
        boss->recs[(last + 1) % 500].unk18 = 3.4028235e38f;
    } else if (dword_78B1EC->recs[dword_78B1EC->last].unk18 != 3.4028235e38f)
        dword_78B1EC->last = (dword_78B1EC->last + 1) % 500;
}

/* hurts every player who is within 2 of one of the records */
void sub_289120(Prop *prop)
{
    Boss1 *boss = dword_78B1EC;
    Vec3 up;
    int i, j;

    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    for (i = 0; i < sub_1CDAE0(); i++) {
        Prop *target = g_players[i].prop;
        for (j = 0; j < 500; j++) {
            if (boss->recs[j].unk18 < 1.0f) {
                if (SQ(g_players[i].unk0B4.x - boss->recs[j].pos.x) + SQ(g_players[i].unk0B4.y - boss->recs[j].pos.y) + SQ(g_players[i].unk0B4.z - boss->recs[j].pos.z) < 4.0f) {
                    Damage hit;
                    sub_B91F0(&hit);
                    hit.unk48 = 0;
                    hit.unk24 = 21;
                    hit.attacker = prop;
                    hit.target = target;
                    hit.position = &boss->recs[j].pos;
                    hit.unk2C = &up;
                    hit.direction = &up;
                    hit.unk34 = 5.0f;
                    hit.unk4C = 0.0f;
                    hit.unk50 = 0.0f;
                    hit.type = 21;
                    hit.amount = 0.05f;
                    sub_BB6C0(&hit);
                    break;
                }
            }
        }
    }
}

/* out = a * m, only the three axes */
void sub_286380(float *out, float *a, float *m)
{
    int i, j;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            out[i * 4 + j] = (a[i * 4] * m[j]) + (a[i * 4 + 1] * m[4 + j]) + (a[i * 4 + 2] * m[8 + j]);
}

#define RADIANS(a) ((a) * 0.017453292f)
#define TURN_BONE(n) matMul(prop->obj->mtx + (n) * 16, prop->obj->mtx + (n) * 16, m);
#define TURN_AXES(n) { \
    memcpy(other, prop->obj->mtx + (n) * 16, sizeof(other)); \
    sub_286380(prop->obj->mtx + (n) * 16, other, m); \
}

/* handler of event 2: turns the parts of its body towards the player, each by a part of the angle. */
void sub_286430(Prop *prop)
{
    Chr *chr = prop->chr;
    float turn = 0.0f;
    RoomMesh *part = (RoomMesh *)prop->obj->model + (58 - prop->obj->model->numParts);
    float m[16], other[16];
    Vec3 place;
    float a, dx, dz;
    int i;

    sub_5CEF0(prop);
    if (dword_78B1EC->turnMode) {
        float half;
        if (dword_78B1EC->turn != 0.0f) {
            if (dword_78B1EC->turn > 0.0f) {
                turn = (dword_78B1EC->turn * 0.75f + 1.0f) * chr->unkB2C;
                if (turn > dword_78B1EC->turn)
                    turn = dword_78B1EC->turn;
            } else if (dword_78B1EC->turn < 0.0f) {
                turn = (dword_78B1EC->turn * 0.75f - 1.0f) * chr->unkB2C;
                if (dword_78B1EC->turn > turn)
                    turn = dword_78B1EC->turn;
            }
            turn *= -1.0f;
        }
        if (dword_78B1EC->turnMode == 2) {
            float t = animSlotGetProgress(prop->obj);
            if (t < 0.5f)
                turn -= (t * 2.0f) * (t * 2.0f) * 50.0f;
            else
                turn -= (1.0f - (float)sqrt((t - 0.5f) * 2.0f)) * 50.0f;
        } else if (dword_78B1EC->turnMode == 3) {
            float t = animSlotGetProgress(prop->obj);
            if (t < 0.5f)
                turn += (t * 2.0f) * (t * 2.0f) * 50.0f;
            else
                turn += (1.0f - (float)sqrt((t - 0.5f) * 2.0f)) * 50.0f;
        }
        sub_153440(m, RADIANS(turn * 0.4f));
        TURN_BONE(2)
        half = RADIANS(turn * 0.5f);
        sub_153440(m, half);
        for (i = 3; i < 6; i++)
            TURN_BONE(i)
        sub_153440(m, RADIANS(turn * 0.6f));
        TURN_BONE(6)
        TURN_BONE(7)
        TURN_BONE(20)
        for (i = 28; i < 35; i++)
            TURN_BONE(i)
        sub_153440(m, RADIANS(turn * 0.78f));
        for (i = 21; i < 23; i++)
            TURN_BONE(i)
        for (i = 12; i < 14; i++)
            TURN_BONE(i)
        sub_153440(m, RADIANS(turn * 0.85f));
        for (i = 23; i < 28; i++)
            TURN_BONE(i)
        for (i = 14; i < 20; i++)
            TURN_BONE(i)
        sub_153440(m, RADIANS(turn * 0.8f));
        TURN_BONE(8)
        TURN_BONE(9)
        for (i = 10; i < 12; i++)
            TURN_BONE(i)
        sub_153440(m, RADIANS(turn * 0.2f));
        if (dword_78B1EC->turnMode == 1) {
            sub_153490(other, RADIANS(turn * 0.05f));
            matMul(m, m, other);
        }
        TURN_AXES(9)
        sub_153440(m, half);
        if (dword_78B1EC->turnMode == 1) {
            sub_153490(other, RADIANS(((turn * 0.1f))));
            matMul(m, m, other);
        }
        TURN_AXES(10)
        TURN_AXES(11)
    }
    if (chr->target) {
        dx = chr->target->pos.x - prop->pos.x;
        dz = chr->target->pos.z - prop->pos.z;
    } else
        dx = dz = 0.0f;
    a = (float)atan2(dx, dz) * 57.295776f;
    if (a < 0.0f)
        a += 360.0f;
    a = wrapDegrees(a - prop->heading);
    place.x = prop->obj->mtx[part->matrix * 16 + 12];
    place.y = prop->obj->mtx[part->matrix * 16 + 13];
    place.z = prop->obj->mtx[part->matrix * 16 + 14];
    sub_153440(m, RADIANS(a - 90.0f));
    memcpy(prop->obj->mtx + part->matrix * 16, m, sizeof(m));
    prop->obj->mtx[part->matrix * 16 + 12] = place.x;
    prop->obj->mtx[part->matrix * 16 + 13] = place.y;
    prop->obj->mtx[part->matrix * 16 + 14] = place.z;
}

/* the same for level 17, without the last turn; keeps the matrices of the parts for what it carries. */
void sub_289720(Prop *prop)
{
    Chr *chr = prop->chr;
    float turn = 0.0f;
    float m[16], other[16];
    int i;

    sub_5CEF0(prop);
    if (dword_78B1EC->turn != 0.0f) {
        if (dword_78B1EC->turn > 0.0f) {
            turn = (dword_78B1EC->turn * 0.75f + 1.0f) * chr->unkB2C;
            if (turn > dword_78B1EC->turn)
                turn = dword_78B1EC->turn;
        } else if (dword_78B1EC->turn < 0.0f) {
            turn = (dword_78B1EC->turn * 0.75f - 1.0f) * chr->unkB2C;
            if (dword_78B1EC->turn > turn)
                turn = dword_78B1EC->turn;
        }
        turn *= -1.0f;
    }
    sub_153440(m, RADIANS(turn * 0.4f));
    TURN_BONE(2)
    sub_153440(m, RADIANS(turn * 0.5f));
    for (i = 3; i < 6; i++)
        TURN_BONE(i)
    sub_153440(m, RADIANS(turn * 0.6f));
    TURN_BONE(6)
    TURN_BONE(7)
    TURN_BONE(20)
    for (i = 28; i < 35; i++)
        TURN_BONE(i)
    sub_153440(m, RADIANS(turn * 0.78f));
    for (i = 21; i < 23; i++)
        TURN_BONE(i)
    for (i = 12; i < 14; i++)
        TURN_BONE(i)
    sub_153440(m, RADIANS(turn * 0.85f));
    for (i = 23; i < 28; i++)
        TURN_BONE(i)
    for (i = 14; i < 20; i++)
        TURN_BONE(i)
    sub_153440(m, RADIANS(turn * 0.8f));
    TURN_BONE(8)
    TURN_BONE(9)
    for (i = 10; i < 12; i++)
        TURN_BONE(i)
    sub_153440(m, RADIANS(turn * 0.2f));
    if (dword_78B1EC->turnMode == 1) {
        sub_153490(other, RADIANS(turn * 0.05f));
        matMul(m, m, other);
    }
    TURN_AXES(9)
    sub_153440(m, RADIANS(turn * 0.5f));
    if (dword_78B1EC->turnMode == 1) {
        sub_153490(other, RADIANS(((turn * 0.1f))));
        matMul(m, m, other);
    }
    TURN_AXES(10)
    TURN_AXES(11)
    if (dword_78B1EC && dword_78B1EC->unk4BCC) {
        for (i = 0; i < dword_78B1EC->unk4BCC->obj->model->numMatrices; i++)
            sub_1531D0(&dword_78B1EC->bones[i], prop->obj->mtx + prop->obj->bones->parts[i] * 16);
    }
}

/* keeps what it carries in place: position, angles and matrices of the boss */
void sub_289E20(Prop *prop)
{
    int i;
    if (!dword_78B1EC->unk4BD0)
        return;
    prop->pos.x = dword_78B1EC->unk4BD0->pos.x;
    prop->pos.y = dword_78B1EC->unk4BD0->pos.y;
    prop->pos.z = dword_78B1EC->unk4BD0->pos.z;
    prop->unk0C4 = prop->heading = dword_78B1EC->unk4BD0->heading;
    prop->unk0C0 = dword_78B1EC->unk4BD0->unk0C0;
    prop->unk0C8 = dword_78B1EC->unk4BD0->unk0C8;
    for (i = 0; i < prop->obj->model->numMatrices; i++)
        sub_1531D0(prop->obj->mtx + i * 16, &dword_78B1EC->bones[i]);
    sub_1531D0(prop->matrix, dword_78B1EC->unk4BD0->matrix);
    prop->flags |= 0x200061;
}

/* a place at random between two records that follow each other, for the smoke of the shots; it spreads with their age */
#define ALONG_SHOTS(spread) { \
    float part = (syncRand() * 2.3283064e-10f); \
    int count = dword_78B1EC->unk3E84; \
    float most = (float)count; \
    int left = (int)((syncRand() * 2.3283064e-10f) * most + 0.5f); \
    int rounds = 0; \
    int i = (dword_78B1EC->last + 1) % 500; \
    int have = 0; \
    int start; \
    Vec3 v; \
    if (!count) { \
        out->x = 0.0f; \
        out->y = 0.0f; \
        out->z = 0.0f; \
        return; \
    } \
    start = i; \
    do { \
        if (dword_78B1EC->recs[i].unk18 < 1.0f) { \
            left--; \
            if (have && left < 0 && dword_78B1EC->recs[i].unk18 > 0.13f) { \
                float size = spread; \
                v.x -= dword_78B1EC->recs[i].pos.x; \
                v.y -= dword_78B1EC->recs[i].pos.y; \
                v.z -= dword_78B1EC->recs[i].pos.z; \
                out->x = v.x * part + dword_78B1EC->recs[i].pos.x; \
                out->y = v.y * part + dword_78B1EC->recs[i].pos.y; \
                out->z = v.z * part + dword_78B1EC->recs[i].pos.z; \
                v.x = (syncRand() * 2.3283064e-10f - 0.5f) * 2.0f; \
                v.y = (syncRand() * 2.3283064e-10f - 0.5f) * 2.0f; \
                v.z = (syncRand() * 2.3283064e-10f - 0.5f) * 2.0f; \
                v.x = (size * size) * v.x; \
                v.y = (size * size) * v.y; \
                v.z = (size * size) * v.z; \
                out->x += v.x; \
                out->y += v.y; \
                out->z += v.z; \
                return; \
            } \
            v.x = dword_78B1EC->recs[i].pos.x; \
            v.y = dword_78B1EC->recs[i].pos.y; \
            v.z = dword_78B1EC->recs[i].pos.z; \
            have = 1; \
        } else \
            have = 0; \
        i = (i + 1) % 500; \
        if (start == i) \
            rounds++; \
    } while (rounds < 2); \
}

void sub_288BD0(int unused, Vec3 *out)
{
    ALONG_SHOTS(dword_78B1EC->recs[i].unk18)
}

void sub_288E20(int unused, Vec3 *out)
{
    ALONG_SHOTS(dword_78B1EC->recs[i].unk18 * 0.2f)
}

/* frees what belongs to the fight */
void sub_28C4A0(Prop *prop)
{
    if (dword_78B1EC->unk4BDC)
        propFree(dword_78B1EC->unk4BDC);
    if (dword_78B1EC->unk4BD8)
        propFree(dword_78B1EC->unk4BD8);
    if (dword_78B1EC->unk4BCC)
        propFree(dword_78B1EC->unk4BCC);
    if (dword_78B1EC->unk4270)
        propFree(dword_78B1EC->unk4270);
    dword_78B1EC->unk4BDC = 0;
    dword_78B1EC->unk4BD8 = 0;
    dword_78B1EC->unk4BCC = 0;
    dword_78B1EC->unk4270 = 0;
}

/* the place of an attack in the row */
static int sub_286F10(int attack)
{
    int i;
    for (i = 0; i < 8; i++)
        if (dword_5208B8[i] == attack)
            return i;
    return 0;
}

#define CHANCE(x) (syncRand() * 2.3283064e-10f < (x))
#define SET_ATTACK(n) { chr->unk9DC = sub_286F10(n); attack = (n); }
#define NEXT_ATTACK(count) { \
    chr->unk9DC++; \
    if (chr->unk9DC >= (count)) \
        chr->unk9DC = 0; \
    attack = dword_5208B8[chr->unk9DC]; \
}

/* which of its two sets of animations is in use: a guess */
static __forceinline void setActive(Prop *prop, int on)
{
    Chr *chr = prop->chr;
    switch (on) {
    case 0:
        chr->unk9E0i = 0;
        sub_5C1C0(prop->obj, 1, 0.4f);
        break;
    case 1:
        chr->unk9E0i = 1;
        sub_5C1C0(prop->obj, 2, 0.4f);
        break;
    }
}

/* chooses the next attack by the direction and the height of its target */
static void sub_286F30(Prop *prop)
{
    Chr *chr = prop->chr;
    int attack;
    int state;

    if (chr->target) {
        dword_78B1EC->turnMode = 1;
        if (dword_78B1EC->attacks < dword_78B1EC->maxAttacks) {
            dword_78B1E0 = chr->unkAF4 - (prop->pos.y - chr->target->pos.y);
            if (absFloat(dword_78B1EC->turn) > 60.0f) {
                if (dword_78B1EC->turn > 90.0f && dword_78B1EC->turn < 150.0f) {
                    SET_ATTACK(4)
                    dword_78B1EC->turnMode = 2;
                } else if (dword_78B1EC->turn < -90.0f && dword_78B1EC->turn > -150.0f) {
                    SET_ATTACK(4)
                    dword_78B1EC->turnMode = 3;
                } else {
                    SET_ATTACK(7)
                    dword_78B1EC->attacks--;
                }
            } else if (dword_78B1E0 < 200.0f) {
                if ((((dword_78B1EC->turn < -4.0f && dword_78B1EC->turn > -40.0f) || dword_78B1E0 < 54.0f) && CHANCE(0.7f)) || CHANCE(0.05f)) {
                    SET_ATTACK(0)
                } else if ((dword_78B1EC->turn > -20.0f && dword_78B1EC->turn < -5.0f && CHANCE(0.8f)) || (dword_78B1EC->turn < 20.0f && dword_78B1EC->turn > 5.0f) || CHANCE(0.05f)) {
                    SET_ATTACK(3)
                } else if ((dword_78B1EC->turn > 3.0f && CHANCE(0.8f)) || CHANCE(0.2f)) {
                    SET_ATTACK(2)
                } else if (dword_78B1EC->turn < 5.0f && CHANCE(0.5f)) {
                    SET_ATTACK(6)
                } else if (CHANCE(0.7f)) {
                    SET_ATTACK(5)
                } else
                    NEXT_ATTACK(7)
            } else if (dword_78B1EC->turn < 5.0f && CHANCE(0.5f)) {
                SET_ATTACK(6)
            } else if (CHANCE(0.8f)) {
                SET_ATTACK(5)
            } else
                NEXT_ATTACK(8)
            dword_78B1EC->attacks++;
        } else if (chr->state == 5) {
            SET_ATTACK(8)
            dword_78B1EC->maxAttacks = 5 - (int)(randomFloat() * -5.0f);
            dword_78B1EC->attacks = 0;
        } else
            SET_ATTACK(9)
    } else
        NEXT_ATTACK(8)

    switch (attack) {
    case 0:
        sub_5F460(prop, 418, 0.33f, 1.3f);
        state = 2;
        break;
    case 1:
        sub_5F460(prop, 417, 0.33f, 1.3f);
        state = 2;
        break;
    case 2:
        sub_5F460(prop, 414, 0.33f, 1.2f);
        state = 2;
        break;
    case 3:
    case 4:
        sub_5F460(prop, 416, 0.33f, 0.9f);
        state = 2;
        break;
    case 7:
        sub_5F460(prop, 413, 0.33f, 2.2f);
        state = 2;
        break;
    case 8:
        sub_5F460(prop, 413, 0.33f, 1.3f);
        state = 2;
        break;
    case 6:
        dword_78B1EC->beam.state = 0;
        sub_5F460(prop, 415, 0.0f, 1.3f);
        state = 2;
        break;
    case 5:
        sub_5F460(prop, 420, 0.33f, 1.0f);
        state = 4;
        break;
    case 9:
        dword_78B1EC->turnMode = 0;
        setActive(prop, 0);
        sub_5F460(prop, 419, 0.33f, 1.0f);
        state = 5;
        break;
    default:
        return;
    }
    if (chr->state != state)
        chr->nextState = state;
}

/* hurts the players it touches from above */
static void sub_287630(Prop *prop)
{
    Vec3 down;
    int i;

    down.x = 0.0f;
    down.y = -1.0f;
    down.z = 0.0f;
    for (i = 0; i < sub_1CDAE0(); i++) {
        Prop *target = g_players[i].prop;
        Vec3 from, to, at, push;
        from.x = target->pos.x;
        from.y = target->pos.y;
        from.z = target->pos.z;
        to.x = target->pos.x;
        to.y = target->pos.y;
        to.z = target->pos.z;
        from.y += g_players[i].height;
        if (prop->obj && sub_D9760(prop, &from, &down, &to, 0, &at, &push, 0)) {
            Damage hit;
            push.x *= 10.0f;
            push.y *= 10.0f;
            push.z *= 10.0f;
            sub_B91F0(&hit);
            if (push.y < -0.5f) {
                push.x *= 2.0f;
                push.y *= 0.5f;
                push.z *= 2.0f;
            }
            hit.unk34 = 5.0f;
            hit.unk4C = 0.85f;
            hit.position = &at;
            hit.direction = &push;
            hit.unk50 = 4.0f;
            hit.unk48 = 0;
            hit.unk24 = 0;
            hit.attacker = prop;
            hit.target = target;
            hit.type = 36;
            hit.amount = 0.8f;
            if (prop->obj->slot[0].anim == 414 || prop->obj->slot[1].anim == 414)
                hit.amount = 0.4f;
            sub_BB6C0(&hit);
        }
    }
}

int sub_286D30(Prop *prop, int event, Damage *hit)
{
    Chr *chr;
    int result = 0;
    switch (event) {
    case 1:
        if (prop->chr->state == 5 && !modelIsPlaying(prop, 421)) {
            RoomMesh *part = (RoomMesh *)prop->obj->model + (58 - prop->obj->model->numParts);
            Vec3 *box = FIELD(Vec3 *, part, 0xAC);
            Vec3 pos;
            float m[16];
            float x, y, z;
            pos.x = box[1].x - box[0].x;
            pos.y = box[1].y - box[0].y;
            pos.z = box[1].z - box[0].z;
            pos.x = pos.x * 0.5f + box[0].x;
            pos.y = pos.y * 0.5f + box[0].y;
            pos.z = pos.z * 0.5f + box[0].z;
            matTransformPoint(prop->obj->mtx + part->matrix * 16, &pos);
            sub_A14B0((Mtx *)m, prop, 1, 0);
            matTransformPoint(m, &pos);
            z = pos.z - hit->position->z;
            y = pos.y - hit->position->y;
            x = pos.x - hit->position->x;
            if ((x * x) + (y * y) + (z * z) < 1.0f) {
                sub_5F460(prop, 421, 0.0f, 1.0f);
                prop->health -= 10.0f;
                sub_21C10(1386, 100.0f, 20.0f, &pos);
                break;
            }
        }
        result = -1;
        break;
    case 2:
        chr = prop->chr;
        if (chr->state != 6) {
            chr->nextState = 6;
            sub_5F460(prop, 422, 0.0f, 1.0f);
        }
        result = -1;
        break;
    case 6:
        prop->flags &= ~1;
        break;
    }
    return result;
}

int sub_2875F0(void *obj)
{
    switch (dword_79094C) {
    case 1:
        return sub_59DB0(obj, 412);
    case 17:
        return sub_59DB0(obj, 571);
    }
    return 0;
}

/* everything as it is before the fight */
void sub_287860(void)
{
    int i;
    dword_78B1EC->last = 0;
    dword_78B1EC->unk3E84 = 0;
    dword_78B1EC->unk3E88 = 0;
    dword_78B1EC->health = 8.0f;
    dword_78B1EC->unk4BC8 = 0.0f;
    dword_78B1EC->thenState = 0;
    dword_78B1EC->thenAnim = 0;
    dword_78B1EC->unk423C = 0.0f;
    dword_78B1EC->state = 0;
    dword_78B1EC->unk4BE8 = 1;
    dword_78B1EC->height = 0.0f;
    dword_78B1EC->unk4270 = 0;
    dword_78B1EC->unk4BD8 = 0;
    dword_78B1EC->rider = 0;
    dword_78B1EC->unk4BDC = 0;
    dword_78B1EC->riderState = 0;
    dword_78B1EC->attacks = 0;
    dword_78B1EC->unk4230 = 0;
    dword_78B1EC->maxAttacks = (int)((int)(randomFloat() * 5.0f) + 5.0f);
    for (i = 0; i < 10; i++) {
        dword_78B1EC->track[0][i].x = 0.0f;
        dword_78B1EC->track[0][i].z = 0.0f;
        dword_78B1EC->track[1][i].x = 0.0f;
        dword_78B1EC->track[1][i].z = 0.0f;
    }
    for (i = 0; i < 2; i++) {
        dword_78B1EC->aim[i].x = 0.0f;
        dword_78B1EC->aim[i].y = 0.0f;
        dword_78B1EC->aim[i].z = 0.0f;
    }
    dword_78B1EC->beam.target = 0;
    dword_78B1EC->trackPos[0] = 0;
    dword_78B1EC->trackPos[1] = 0;
    dword_78B1EC->turnMode = 0;
    dword_78B1EC->hits[0] = 0;
    dword_78B1EC->hits[1] = 0;
    dword_78B1EC->unk4248 = 0;
    dword_78B1EC->unk4238 = 0.0f;
    dword_78B1EC->hitDirs[0].x = 0.0f;
    dword_78B1EC->hitDirs[0].y = 0.0f;
    dword_78B1EC->hitDirs[0].z = 0.0f;
    dword_78B1EC->hitDirs[1].x = 0.0f;
    dword_78B1EC->hitDirs[1].y = 0.0f;
    dword_78B1EC->hitDirs[1].z = 0.0f;
    dword_78B1EC->unk4264.x = 0.0f;
    dword_78B1EC->unk4264.y = 0.0f;
    dword_78B1EC->unk4264.z = 0.0f;
    for (i = 0; i < 6; i++) {
        dword_78B1EC->parts[i].prop = 0;
        dword_78B1EC->parts[i].node = -1;
        dword_78B1EC->parts[i].angle = 0.0f;
        dword_78B1EC->parts[i].state = 0;
        dword_78B1EC->parts[i].radius = 5.0f;
        dword_78B1EC->parts[i].time = 0.0f;
        dword_78B1EC->parts[i].side = 1;
        dword_78B1EC->parts[i].dir.x = 0.0f;
        dword_78B1EC->parts[i].dir.y = 0.0f;
        dword_78B1EC->parts[i].dir.z = 0.0f;
        dword_78B1EC->parts[i].rise = 0.0f;
        dword_78B1EC->parts[i].height = 0.0f;
        dword_78B1EC->parts[i].unk40 = 8.0f;
        dword_78B1EC->parts[i].heading = 0.0f;
        dword_78B1EC->parts[i].state = 0;
        dword_78B1EC->parts[i].target = 0;
    }
}

void sub_287E00(void)
{
    dword_78B1EC = memAlloc(sizeof(Boss1), 1);
    sub_2A62C0();
    sub_287860();
}

void sub_287E20(Prop *prop, Vec3 *pos)
{
    Chr *chr = prop->chr;
    Boss1Beam *b = &dword_78B1EC->beam;
    if ((dword_79094C == 1 && dword_5208B8[chr->unk9DC] == 6) || (dword_79094C == 17 && chr->state == 6)) {
        float t = animSlotGetProgress(prop->obj);
        if (dword_78B1EC->beam.state == 0) {
            if (t < 0.45f) {
                dword_78B1EC->beam.power = t * 8.0f;
                emitterSetPos(b->emitter, pos);
                sub_10EB90(b->emitter, dword_78B1EC->beam.power);
            } else {
                Vec3 v;
                float inv;
                                v.x = dword_78B1EC->aim[dword_78B1EC->beam.target].x - pos->x; v.y = dword_78B1EC->aim[dword_78B1EC->beam.target].y - pos->y; v.z = dword_78B1EC->aim[dword_78B1EC->beam.target].z - pos->z;
                b->pos.x = pos->x; b->pos.y = pos->y; b->pos.z = pos->z;
                inv = 1.0f / (float)sqrt((v.x * v.x) + (v.y * v.y) + (v.z * v.z));
                b->dir.x = inv * v.x;
                b->dir.y = inv * v.y;
                b->dir.z = inv * v.z;
                sub_10EB90(b->emitter, 0.0f);
                dword_78B1EC->beam.state = 1;
            }
        } else if (dword_78B1EC->beam.state == 1) {
            sub_EA9C0(52, &b->pos, &b->dir, 0.3f, prop, chr, 2, 1, prop->roomNum, 14, 12, 0.1f);
            sub_10EB90(b->emitter, 0.0f);
            dword_78B1EC->beam.state = 2;
        }
    } else {
        dword_78B1EC->beam.power = 0.0f;
        dword_78B1EC->beam.state = 2;
        sub_10EB90(b->emitter, 0.0f);
    }
}

void sub_288B80(void)
{
    int i;
    for (i = 0; i < 500; i++)
        dword_78B1EC->recs[i].unk18 = 3.4028235e38f;
    dword_78B1EC->last = 499;
    dword_78B1EC->unk3E84 = 0;
}

/* a place near one of its parts */
void sub_289080(int unused, Vec3 *out, int unused2, int part)
{
    float r = randomFloat() * 0.2f - 0.1f;
    if (dword_78B1EC->parts[part].prop) {
        out->x = dword_78B1EC->parts[part].prop->pos.x + r;
        out->y = dword_78B1EC->parts[part].prop->pos.y + r;
        out->z = dword_78B1EC->parts[part].prop->pos.z + r;
    }
}

/* keep the last places of a player, and work out where it will be; out x and y: from the boss to there. z is not set. */
void sub_289290(Prop *prop, int player, Vec3 *out)
{
    int next;
    dword_78B1EC->track[player][dword_78B1EC->trackPos[player]].x = g_players[player].prop->pos.x;
    dword_78B1EC->track[player][dword_78B1EC->trackPos[player]].z = g_players[player].prop->pos.z;
    dword_78B1EC->trackPos[player]++;
    if (dword_78B1EC->trackPos[player] >= 10)
        dword_78B1EC->trackPos[player] = 0;
    next = dword_78B1EC->trackPos[player] + 1;
    if (next >= 10)
        next = 0;
    out->x = g_players[player].prop->pos.x - dword_78B1EC->track[player][next].x;
    out->y = g_players[player].prop->pos.z - dword_78B1EC->track[player][next].z;
    dword_78B1EC->aim[player].x = out->x + g_players[player].prop->pos.x;
    dword_78B1EC->aim[player].y = g_players[player].prop->pos.y;
    dword_78B1EC->aim[player].z = out->y + g_players[player].prop->pos.z;
    out->x = dword_78B1EC->aim[player].x - prop->pos.x;
    out->y = dword_78B1EC->aim[player].z - prop->pos.z;
}

/* two players: which one has to be turned to less. The z it tests is never set (the original's mistake). */
Prop *sub_289410(Prop *prop)
{
    float a[2] = { 180.0f, 180.0f };
    int i;
    for (i = 0; i < 2; i++) {
        if (g_players[i].prop) {
            Vec3 v;
            sub_289290(prop, i, &v);
            if (absFloat(v.x) < 0.001f) {
                if (v.z < 0.0f)
                    a[i] = 180.0f;
                else
                    a[i] = 0.0f;
            } else
                a[i] = (float)atan2(v.x, v.y) * 57.295776f;
            a[i] = wrapDegrees(prop->heading - a[i]);
        }
    }
    if (absFloat(a[0]) < absFloat(a[1])) {
        dword_78B1EC->beam.target = 0;
        dword_78B1EC->turn = a[0];
        return g_players[0].prop;
    }
    dword_78B1EC->beam.target = 1;
    dword_78B1EC->turn = a[1];
    return g_players[1].prop;
}

void sub_2895A0(Prop *prop)
{
    Chr *chr = prop->chr;
    Vec3 v;
    float a;
    if (byte_7DE455 == 10 && g_numPlayers > 1) {
        chr->target = sub_289410(prop);
        return;
    }
    chr->target = g_players[0].prop;
    sub_289290(prop, 0, &v);
    if (absFloat(v.x) < 0.001f) {
        if (v.z < 0.0f)
            a = 180.0f;
        else
            a = 0.0f;
    } else
        a = (float)atan2(v.x, v.y) * 57.295776f;
    dword_78B1EC->turn = wrapDegrees(prop->heading - a);
}

/* its Prop.onHit while it fights: some weapons hurt it more, and hits above 5 count for more or less. A guess */
void sub_289690(Damage *hit)
{
    int weapon = sub_D6A80();
    float scale = 0.1f;
    if (weapon == 15 || weapon == 17 || weapon == 13)
        scale = 0.4f;
    else if (weapon == 11)
        scale = 0.2f;
    if (hit->position->y > 5.0f)
        scale *= 1.2f;
    hit->target->health -= hit->amount * scale;
    if (hit->target->health < 0.0f)
        hit->target->health = 0.0f;
}

/* look its parts up */
void sub_289F30(void)
{
    findPart(0, 'RAG0');
    findPart(1, 'RAG1');
    findPart(2, 'RAG2');
    findPart(3, 'RAG3');
    findPart(4, 'RAG4');
    findPart(5, 'RAG5');
}

/* place the free parts around the boss */
void sub_28A0A0(Prop *prop)
{
    int i, n = 0;
    for (i = 0; i < 6; i++) {
        if (n >= 3)
            return;
        if (!dword_78B1EC->parts[i].state) {
            float a;
            Vec3 v;
            dword_78B1EC->parts[i].angle = n * 120.0f;
            a = (dword_78B1EC->parts[i].angle + prop->heading) * 0.017453292f;
            v.x = (float)cos(a) * 5.0f - 11.8f;
            v.z = 56.295f - (float)sin(a) * 5.0f;
            if (n % 2 == 0) {
                dword_78B1EC->parts[i].height = 0.0f;
                dword_78B1EC->parts[i].side = 1;
            } else {
                dword_78B1EC->parts[i].height = 2.0f;
                dword_78B1EC->parts[i].side = -1;
            }
            v.y = dword_78B1EC->parts[i].height - 100.279f;
            dword_78B1EC->parts[i].prop->pos.x = v.x;
            dword_78B1EC->parts[i].prop->pos.y = v.y;
            dword_78B1EC->parts[i].prop->pos.z = v.z;
            dword_78B1EC->parts[i].prop->health = 2.0f;
            dword_78B1EC->parts[i].prop->flags |= 0x71;
            if (dword_78B1EC->parts[i].prop->flags & 0x10000)
                sub_E0520(dword_78B1EC->parts[i].prop);
            U8(dword_78B1EC->parts[i].prop, 0x33) = i;
            dword_78B1EC->parts[i].radius = 5.0f;
            dword_78B1EC->parts[i].state = 1;
            dword_78B1EC->parts[i].time = 0.0f;
            dword_78B1EC->parts[i].unk40 = 8.0f;
            n++;
        }
    }
}

/* the nearest of its path nodes, and the one that was the nearest before it (not always the second nearest) */
void sub_28A290(Vec3 *pos, int *nearest)
{
    float best = 3.4028235e38f;
    int i;
    nearest[0] = -1;
    nearest[1] = -1;
    for (i = 0; i < 13; i++) {
        PathNode *node = &g_pathNodes[dword_78B1EC->nodes[i]];
        float z = node->pos.z - pos->z;
        float y = node->pos.y - pos->y;
        float x = node->pos.x - pos->x;
        float d = x * x + y * y + z * z;
        if (d < best) {
            best = d;
            nearest[1] = nearest[0];
            nearest[0] = i;
        }
    }
}

/* move a part along a direction, which it follows by at most maxTurn degrees, away from the walls and trembling a little.
   dir becomes the step it made. */
void sub_28A650(Vec3 *dir, Boss1Part *part, float speed, float maxTurn)
{
    Prop *prop = part->prop;
    Vec3 hit, normal;
    float pitch, yaw, heading, d, inv;
    sub_153CD0(dir, &pitch, &yaw);
    if (yaw < 0.0f)
        yaw += 360.0f;
    d = wrapDegrees((yaw - prop->heading));
    if (d > maxTurn)
        prop->heading += maxTurn;
    else if (d < 0.0f - maxTurn)
        prop->heading -= maxTurn;
    else
        prop->heading += d;
    if (prop->heading > 360.0f)
        prop->heading -= 360.0f;
    if (prop->heading < 0.0f)
        prop->heading += 360.0f;
    heading = prop->heading;
    prop->unk0C4 = heading;
    d = wrapDegrees(pitch - prop->unk0C0);
    if (d > maxTurn)
        prop->unk0C0 += maxTurn;
    else if (d < (0.0f - maxTurn))
        prop->unk0C0 -= maxTurn;
    else
        prop->unk0C0 += d;
    if (prop->unk0C0 > 360.0f)
        prop->unk0C0 -= 360.0f;
    if (prop->unk0C0 < 0.0f)
        prop->unk0C0 += 360.0f;
    sub_153C60(dir, prop->unk0C0, heading);
    inv = speed / (float)sqrt((dir->x * dir->x) + (dir->y * dir->y) + (dir->z * dir->z));
    dir->x = inv * dir->x;
    dir->y = inv * dir->y;
    dir->z = inv * dir->z;
    if (sub_919D0(g_roomObjs[prop->roomNum]->obj, &prop->pos, dir, 1, &hit, &normal, 0)) {
        float dx = hit.x - prop->pos.x;
        float dy = hit.y - prop->pos.y;
        float dz = hit.z - prop->pos.z;
        float dist = dx * dx + dy * dy + dz * dz;
        if (dist < 18.0f) {
            float f = (1.0f - dist * (1.0f / 18.0f)) * 0.7f;
            dir->x = dir->x * (1.0f - f) + normal.x * f;
            dir->y = dir->y * (1.0f - f) + normal.y * f;
            dir->z = dir->z * (1.0f - f) + normal.z * f;
        }
    }
    prop->pos.x += randomFloat() * 0.02f + dir->x - 0.01f;
    prop->pos.y += randomFloat() * 0.02f + dir->y - 0.01f;
    prop->pos.z += randomFloat() * 0.02f + dir->z - 0.01f;
}

float sub_28A9D0(float angle, int target)
{
    int i;
    for (i = 0; i < 6; i++) {
        if (dword_78B1EC->parts[i].state == 5 && dword_78B1EC->parts[i].target == target) {
            float d = wrapDegrees(dword_78B1EC->parts[i].heading - angle);
            if (absFloat(d) < 45.0f) {
                if (d > 0.0f)
                    angle -= 45.0f - d;
                else
                    angle = d + angle + 45.0f;
            }
        }
    }
    return angle;
}

/* move the parts: 1 to 3 circle the boss, 4 fly from node to node, 5 follow a player and bite, 6 gone. The original returns after one that
   is gone, so the parts behind it stand still for a tick. */
void sub_28AAA0(Prop *boss)
{
    int bites = 0;
    int i, j;
    for (i = 0; i < 6; i++) {
        Boss1Part *part;
        Prop *prop;
        Vec3 old, v;
        Vec3 apart;     /* between the part and a player: from the part in state 4, from the player in state 5. One for both: a guess */
        float pitch, yaw;
        if (dword_78B1EC->parts[i].state > 0) {
            prop = dword_78B1EC->parts[i].prop;
            part = &dword_78B1EC->parts[i];
            old.x = prop->pos.x;
            old.y = prop->pos.y;
            old.z = prop->pos.z;
            if (part->state == 1) {
                float t;
                part->time += dword_4E7948 * 0.01f;
                t = part->time * part->time;
                part->angle += (dword_4E7948 + t) * part->side;
                if (part->angle > 360.0f)
                    part->angle -= 360.0f;
                if (part->time > 1.0f) {
                    part->radius += t * 0.05f;
                    part->radius += 0.03f;
                    part->time = 0.0f;
                    part->state = 3;
                } else
                    part->radius += t * 0.06f;
                part->rise = 0.18f - t * 0.15f;
                prop->pos.y += part->rise;
                sub_10EB90(dword_78B1EC->parts[i].emitters[0], 5.0f);
                sub_10EB90(dword_78B1EC->parts[i].emitters[1], 5.0f);
            } else if (part->state == 2) {
                part->time += dword_4E7948 * 0.02f;
                part->angle += (dword_4E7948 * 2.0f) * part->side;
                if (part->angle > 360.0f)
                    part->angle -= 360.0f;
                if (part->time > 1.0f) {
                    part->radius -= 0.12f;
                    part->time = 0.0f;
                    part->state = 4;
                } else
                    part->radius -= part->time * part->time * 0.12f;
            } else if (part->state == 3) {
                part->angle += part->side * dword_4E7948 * 0.5f;
                if (part->angle > 360.0f)
                    part->angle -= 360.0f;
                part->radius += 0.08f;
                if (part->rise > -0.07f)
                    part->rise -= 0.001f;
                sub_10EB90(dword_78B1EC->parts[i].emitters[0], 5.0f);
                sub_10EB90(dword_78B1EC->parts[i].emitters[1], 5.0f);
                if (part->radius > 11.0f) {
                    int nearest[2];
                    sub_28A290(&prop->pos, nearest);
                    if (nearest[0] > -1) {
                        if (nearest[1] > -1) {
                            Vec3 way;       /* of the part past a node, for one node after the other; its product with the last step says how far */
                            float first, second;    /* that x and z stand together in both sums is a guess */
                            way.x = prop->pos.x - g_pathNodes[dword_78B1EC->nodes[nearest[0]]].pos.x;
                            way.y = prop->pos.y - g_pathNodes[dword_78B1EC->nodes[nearest[0]]].pos.y;
                            way.z = prop->pos.z - g_pathNodes[dword_78B1EC->nodes[nearest[0]]].pos.z;
                            first = (part->dir.x * way.x + part->dir.z * way.z) + (part->dir.y * way.y);
                            way.x = prop->pos.x - g_pathNodes[dword_78B1EC->nodes[nearest[1]]].pos.x;
                            way.y = prop->pos.y - g_pathNodes[dword_78B1EC->nodes[nearest[1]]].pos.y;
                            way.z = prop->pos.z - g_pathNodes[dword_78B1EC->nodes[nearest[1]]].pos.z;
                            second = (part->dir.x * way.x + part->dir.z * way.z) + (part->dir.y * way.y);
                            if (first < second)
                                part->node = nearest[0];
                            else
                                part->node = nearest[1];
                        } else
                            part->node = nearest[0];
                    } else
                        part->node = nearest[1] > -1 ? nearest[1] : 0;
                    part->state = 4;
                } else if (part->side == 1) {
                    if (prop->pos.y > -93.3f)
                        prop->pos.y += part->rise * dword_4E7948;
                } else if (prop->pos.y > -91.3f)
                    prop->pos.y += part->rise * dword_4E7948;
            } else if (part->state == 4) {
                PathNode *node = pathGetNode(dword_78B1EC->nodes[part->node]);
                v.x = (syncRand() * 2.3283064e-10f) * 0.5f + (node->pos.x - prop->pos.x);
                v.y = node->pos.y + part->height + 2.0f - prop->pos.y;
                v.z = (syncRand() * 2.3283064e-10f) * 0.5f + (node->pos.z - prop->pos.z);
                sub_28A650(&v, part, 0.06f, 1.8f);
                v.x = node->pos.x - prop->pos.x;
                v.z = node->pos.z - prop->pos.z;
                if (v.x * v.x + v.z * v.z < 3.0f) {
                    part->node -= part->side;
                    if (part->node >= 13)
                        part->node = 0;
                    else if (part->node < 0)
                        part->node = 12;
                }
                for (j = 0; j < g_numPlayers; j++) {
                    apart.x = g_players[j].unk0B4.x - prop->pos.x;
                    apart.z = g_players[j].unk0B4.z - prop->pos.z;
                    if (apart.x * apart.x + apart.z * apart.z < 5.0f) {
                        sub_153CD0(&v, &pitch, &yaw);
                        if (yaw < 0.0f)
                            yaw += 360.0f;
                        part->target = j;
                        part->heading = sub_28A9D0(yaw, j);
                        part->state = 5;
                        sub_BA700(176, 0, 1.0f, sub_A5A60(prop));
                        break;
                    }
                }
            } else if (part->state == 5) {
                int target = part->target;
                Vec3 to;
                float d;
                sub_153C60(&v, 0.0f, part->heading);
                v.x *= 0.7f;
                v.y *= 0.7f;
                v.z *= 0.7f;
                to.x = g_players[target].unk0B4.x - v.x;
                to.y = g_players[target].unk0B4.y - v.y;
                to.z = g_players[target].unk0B4.z - v.z;
                v.x = to.x - prop->pos.x;
                v.y = to.y - prop->pos.y;
                v.z = to.z - prop->pos.z;
                sub_28A650(&v, part, 0.052f, 3.0f);
                apart.x = prop->pos.x - g_players[target].unk0B4.x;
                apart.y = prop->pos.y - g_players[target].unk0B4.y;
                apart.z = prop->pos.z - g_players[target].unk0B4.z;
                d = apart.x * apart.x + apart.y * apart.y + apart.z * apart.z;
                if (d < 1.25f) {
                    if (d > 0.01f) {
                        d = 0.7f / (float)sqrt(d);
                        apart.x = d * apart.x;
                        apart.y = d * apart.y;
                        apart.z = d * apart.z;
                        prop->pos.x = g_players[target].unk0B4.x + apart.x;
                        prop->pos.y = g_players[target].unk0B4.y + apart.y;
                        prop->pos.z = g_players[target].unk0B4.z + apart.z;
                    }
                    bites = 1;
                } else
                    bites = 0;
            } else if (part->state == 6) {
                part->state = 0;
                prop->pos.x = -12.73f;
                prop->pos.y = -101.5f;
                prop->pos.z = 62.42f;
                prop->health = 2.0f;
                dword_78B1EC->parts[i].prop->flags &= ~1;
                sub_5F460(prop, 579, 0.0f, 1.0f);
                return;
            }
            if (part->state != 6) {
                if (part->state != 4 && part->state != 5) {
                    float s = (float)sin(part->angle * 0.017453292f), c = (float)cos(part->angle * 0.017453292f);
                    prop->pos.x = c * part->radius - 11.8f;
                    prop->pos.z = 56.295f - s * part->radius;
                    part->dir.x = prop->pos.x - old.x;
                    part->dir.y = prop->pos.y - old.y;
                    part->dir.z = prop->pos.z - old.z;
                    sub_153CD0(&part->dir, &pitch, &yaw);
                    prop->heading = yaw;
                    prop->unk0C4 = yaw;
                    prop->unk0C0 = pitch;
                }
                if (prop->health == 1.0f) {
                    sub_EFBD0(27, 23, &prop->pos, 0, 0, 0, 0.0f, 1);
                    part->state = 6;
                }
                if (sub_59DD0(prop->obj)) {
                    if (part->state == 5 && bites) {
                        Damage hit;
                        sub_5F460(prop, 580, 0.0f, 1.0f);
                        sub_B91F0(&hit);
                        hit.unk48 = 0;
                        hit.unk24 = 0;
                        hit.attacker = boss;
                        hit.target = g_players[part->target].prop;
                        hit.unk34 = 5.0f;
                        hit.unk4C = 0.5f;
                        hit.unk50 = 2.0f;
                        hit.position = &prop->pos;
                        hit.direction = &FIELD(Vec3, prop, 0xB4);
                        hit.type = 36;
                        hit.amount = 1.0f;
                        sub_BB6C0(&hit);
                    } else if (modelIsPlaying(prop, 579) && randomFloat() < 0.5f) {
                        if (randomFloat() < 0.5f)
                            sub_5F460(prop, 581, 0.0f, 1.0f);
                        else
                            sub_5F460(prop, 582, 0.0f, 1.0f);
                    } else
                        sub_5F460(prop, 579, 0.0f, 1.0f);
                }
            }
            if (part->unk40 > 0.0f) {
                part->unk40 -= (1.0f / dword_4E8CEC) * dword_4E7948;
                if (part->unk40 < 0.0f)
                    part->unk40 = 0.0f;
            }
            if (part->unk40 > 1.0f) {
                sub_10EB90(dword_78B1EC->parts[i].emitters[0], 4.0f);
                sub_10EB90(dword_78B1EC->parts[i].emitters[1], 4.0f);
            } else {
                sub_10EB90(dword_78B1EC->parts[i].emitters[0], part->unk40);
                sub_10EB90(dword_78B1EC->parts[i].emitters[1], part->unk40);
            }
        } else {
            sub_10EB90(dword_78B1EC->parts[i].emitters[0], 0.0f);
            sub_10EB90(dword_78B1EC->parts[i].emitters[1], 0.0f);
        }
    }
}

/* is a player above the height -75 */
int sub_28B730(void)
{
    int i;
    for (i = 0; i < g_numPlayers; i++)
        if (g_players[i].prop->pos.y > -75.0f)
            return 1;
    return 0;
}

/* the platform goes down to a depth once the fight has lasted long enough */
#define SINK(after, depth, next) \
    if (dword_78B1EC->unk423C > after) { \
        if (!dword_78B1EC->unk4BE8) { \
            sub_21C10(1508, 200.0f, 2.0f, sub_A5A60(dword_78B1EC->unk4BD8)); \
            dword_78B1EC->unk4BE8 = 1; \
        } \
        if (dword_78B1EC->unk4BD8->pos.y > depth) { \
            dword_78B1EC->unk4BD8->pos.y -= 0.05f; \
            if (dword_78B1EC->unk4BD8->pos.y < depth) \
                dword_78B1EC->unk4BD8->pos.y = depth; \
        } else \
            dword_78B1EC->state = next; \
    } else if (dword_78B1EC->unk4BE8) { \
        sub_21C10(1507, 200.0f, 2.0f, sub_A5A60(dword_78B1EC->unk4BD8)); \
        dword_78B1EC->unk4BE8 = 0; \
    }

/* lets the platform sink step by step, and ends the fight when it is down: a guess */
void sub_28B780(Chr *chr)
{
    if (dword_78B1EC->state <= 0)
        return;
    if (chr->state < 14) {
        if (dword_78B1EC->state == 1) {
            SINK(20.0f, -79.8f, 2)
        } else if (dword_78B1EC->state == 2) {
            SINK(50.0f, -81.8f, 3)
        } else if (dword_78B1EC->state == 3) {
            SINK(80.0f, -83.8f, 4)
        } else if (chr->state < 12) {
            if (dword_78B1EC->rider) {
                if (byte_7DE455 == 10 && g_numPlayers > 1)
                    sub_21C10(2423, 100.0f, 2.0f, &dword_78B1EC->rider->pos);
                else
                    sub_21C10(2390, 100.0f, 2.0f, &dword_78B1EC->rider->pos);
            }
            if (chr->state != 12)
                chr->nextState = 12;
        }
    } else if (dword_78B1EC->state == 5) {
        if (dword_78B1EC->height < 1.0f && !sub_28B730())
            dword_78B1EC->height += 0.001f;
        else
            dword_78B1EC->state = 6;
    }
}

void sub_28C2F0(Damage *hit)
{
    if (hit->unk14 == 33) {
        if (dword_78B1EC->hits[0])
            dword_78B1EC->hits[1] = hit->position;
        else
            dword_78B1EC->hits[0] = hit->position;
        dword_78B1EC->health -= 2.6666667f;
    } else if (hit->unk24 == 24)
        dword_78B1EC->health -= 0.03f;
    else
        dword_78B1EC->health -= hit->amount * 0.8f;
}

#define PUT_FLOAT(v) { *g_vtxOut = (v); g_vtxOut++; }
#define PUT_INT(v)   { *(int *)g_vtxOut = (v); g_vtxOut++; }
#define POST_VERTEX(x, y, z) PUT_FLOAT(x) PUT_FLOAT(y) PUT_FLOAT(z) PUT_INT(0x64060606)

/* a thin square post upwards from a point, and with legs four slanted ones from there to a square of 1.5 by 3 below it: what a platform hangs on. A guess */
void sub_28BA60(Vec3 *pos, float length, int legs)
{
    float y = pos->y + 1.0f;
    float top = y + length;
    float z = pos->z + 1.0f;
    int i;

    sub_1CD90(2, 129, 0, 10, 0);
    POST_VERTEX(pos->x + 0.05f, y, z);
    POST_VERTEX(pos->x + 0.05f, top, z);
    POST_VERTEX(pos->x, y, z + 0.05f);
    POST_VERTEX(pos->x, top, z + 0.05f);
    POST_VERTEX(pos->x - 0.05f, y, z);
    POST_VERTEX(pos->x - 0.05f, top, z);
    POST_VERTEX(pos->x, y, z - 0.05f);
    POST_VERTEX(pos->x, top, z - 0.05f);
    POST_VERTEX(pos->x + 0.05f, y, z);
    POST_VERTEX(pos->x + 0.05f, top, z);
    sub_1D380();
    if (legs > 0) {
        struct { float x, z; } foot[4];
        foot[0].x = pos->x + 0.75f;
        foot[0].z = z + 1.5f;
        foot[1].x = pos->x + 0.75f;
        foot[1].z = z - 1.5f;
        foot[2].x = pos->x - 0.75f;
        foot[2].z = z - 1.5f;
        foot[3].x = pos->x - 0.75f;
        foot[3].z = z + 1.5f;
        top = pos->y + 0.25f;
        for (i = 0; i < 4; i++) {
            sub_1CD90(2, 129, 0, 10, 0);
            POST_VERTEX(foot[i].x + 0.05f, top, foot[i].z);
            POST_VERTEX(pos->x + 0.05f, y, z);
            POST_VERTEX(foot[i].x, top, foot[i].z + 0.05f);
            POST_VERTEX(pos->x, y, z + 0.05f);
            POST_VERTEX(foot[i].x - 0.05f, top, foot[i].z);
            POST_VERTEX(pos->x - 0.05f, y, z);
            POST_VERTEX(foot[i].x, top, foot[i].z - 0.05f);
            POST_VERTEX(pos->x, y, z - 0.05f);
            POST_VERTEX(foot[i].x + 0.05f, top, foot[i].z);
            POST_VERTEX(pos->x + 0.05f, y, z);
            sub_1D380();
        }
    }
}

/* place the boss, and what it carries */
void sub_28C1C0(Prop *prop)
{
    sub_5CEF0(prop);
    if (dword_78B1EC->state == 5)
        prop->pos.y += dword_78B1EC->height;
    else if (dword_78B1EC->state == 7) {
        prop->matrix[0] = dword_78B1EC->axes[2].x;
        prop->matrix[1] = dword_78B1EC->axes[2].y;
        prop->matrix[2] = dword_78B1EC->axes[2].z;
        prop->matrix[4] = dword_78B1EC->axes[1].x;
        prop->matrix[5] = dword_78B1EC->axes[1].y;
        prop->matrix[6] = dword_78B1EC->axes[1].z;
        prop->matrix[8] = dword_78B1EC->axes[0].x;
        prop->matrix[9] = dword_78B1EC->axes[0].y;
        prop->matrix[10] = dword_78B1EC->axes[0].z;
    }
    if (dword_78B1EC->rider && dword_78B1EC->riderState == 2) {
        dword_78B1EC->rider->heading = 0.0f;
        dword_78B1EC->rider->unk0C4 = 0.0f;
        dword_78B1EC->rider->pos.y = prop->pos.y + 2.75f;
    }
}

/* the colours of the boss: they pulse faster the less health it has. A guess */
void sub_28C390(Prop *prop)
{
    float t = (1.0f / dword_4E8CEC) * dword_7497A8;
    float lost = (8.0f - dword_78B1EC->health) * 0.5f;
    float a = (sinTurn((lost + 1.0f) * t * 6.2831855f) + 1.0f) * 0.15f + 0.5f;
    dword_78B1EC->light.ambient.x = a;
    dword_78B1EC->light.ambient.y = a - lost * 0.125f;
    dword_78B1EC->light.ambient.z = a - lost * 0.125f;
    dword_78B1EC->light.strength[2] = 0.1f;
    dword_78B1EC->light.yaw[2] = dword_78B1EC->light.pitch[2] = 6.2831855f;
    prop->light = &dword_78B1EC->light;
    prop->obj->unk1F6 |= 0x10;
}

void sub_28C540(Prop *prop)
{
    sub_942B0(prop->obj, 8);
}

int sub_28C560(Prop *prop, int event, Damage *hit)
{
    int result = 0;
    switch (event) {
    case 6:
        prop->flags &= ~1;
        break;
    case 5:
        if (dword_78B1EC->unk4BDC)
            propFree(dword_78B1EC->unk4BDC);
        if (dword_78B1EC->unk4BD8)
            propFree(dword_78B1EC->unk4BD8);
        if (dword_78B1EC->unk4BCC)
            propFree(dword_78B1EC->unk4BCC);
        if (dword_78B1EC->unk4270)
            propFree(dword_78B1EC->unk4270);
        dword_78B1EC->unk4BDC = 0;
        dword_78B1EC->unk4BD8 = 0;
        dword_78B1EC->unk4BCC = 0;
        dword_78B1EC->unk4270 = 0;
    case 1:
    case 2:
        result = -1;
        break;
    }
    return result;
}

#define RANDOM() (syncRand() * 2.3283064e-10f)     /* 0 to 1; a guess: without its brackets 10 bytes of sub_28C640 differ */

/* fires four shots from between its two muzzles while both point the same way */
void sub_28C640(Prop *prop)
{
    Chr *chr = prop->chr;
    Vec3 pos, dir, dir2;
    float a, b, length, scale;

    dir.x = 0.93597102f;
    dir.y = 0.35207599f;
    dir.z = 0.0f;
    dir2.x = 0.93597102f;
    dir2.y = 0.35207599f;
    dir2.z = 0.0f;
    matRotateVec(prop->obj->mtx + 10 * 16, &dir);
    matRotateVec(prop->obj->mtx + 11 * 16, &dir2);
    if (dir2.z * dir.z + dir2.y * dir.y + dir2.x * dir.x < 0.5f && (chr->state == 3 || chr->state == 4 || chr->state == 5)) {
        a = RANDOM();
        b = RANDOM();
        sub_10EB90(dword_78B1EC->unk3E8C[0], dword_78B1EC->unk3E84 * 0.03f);
        sub_10EB90(dword_78B1EC->unk3E8C[1], dword_78B1EC->unk3E84 * 0.03f);
        sub_289120(prop);
        dir.x = (dir2.x + dir.x) * 0.5f;
        dir.y = (dir2.y + dir.y) * 0.5f;
        dir.z = (dir2.z + dir.z) * 0.5f;
        length = dir.z * dir.z + dir.y * dir.y + dir.x * dir.x;
        scale = divSqrt(20.0f, length);
        dir.x *= scale;
        dir.y *= scale;
        dir.z *= scale;
        matRotateVec(prop->matrix, &dir);
        pos.x = prop->obj->mtx[10 * 16 + 12];
        pos.y = prop->obj->mtx[10 * 16 + 13];
        pos.z = prop->obj->mtx[10 * 16 + 14];
        matRotateVec(prop->matrix, &pos);
        pos.x += prop->pos.x;
        pos.y += prop->pos.y;
        pos.z += prop->pos.z;
        sub_288AB0(&pos, &dir, 1, 0);
        pos.x += a;
        pos.y += b;
        pos.z += a;
        sub_288AB0(&pos, &dir, 1, 0);
        pos.x -= b;
        pos.y -= a;
        pos.z -= b;
        sub_288AB0(&pos, &dir, 1, 0);
        pos.x += a;
        pos.y += a;
        pos.z += a;
        sub_288AB0(&pos, &dir, 1, 0);
    } else {
        sub_10EB90(dword_78B1EC->unk3E8C[0], 0.0f);
        sub_10EB90(dword_78B1EC->unk3E8C[1], 0.0f);
        if (dword_78B1EC->recs[dword_78B1EC->last].unk18 != 3.4028235e38f)
            dword_78B1EC->last = (dword_78B1EC->last + 1) % 500;
    }
}

/* the same as sub_28C640 for level 17: every shot keeps the path node it is nearest to. In state 12 it fires down on its rider: a guess.
   NONMATCHING: the original copies rider to a second register for the height, and the registers after it are others; nothing else differs.
   Differential test: INCOMPLETE with seeds 1, 77 and 5303 (598 runs the same, none different, 72% of the code reached) */
void sub_28CA40(Prop *prop)
{
    int state;
    Chr *chr = prop->chr;
    Vec3 dir, dir2;

    dir.x = 0.93597102f;
    dir.y = 0.35207599f;
    dir.z = 0.0f;
    dir2.x = 0.93597102f;
    dir2.y = 0.35207599f;
    dir2.z = 0.0f;
    matRotateVec(prop->obj->mtx + 10 * 16, &dir);
    matRotateVec(prop->obj->mtx + 11 * 16, &dir2);
    state = chr->state;
    if (state == 7 && dir2.z * dir.z + dir2.y * dir.y + dir2.x * dir.x < 0.5f) {
        Vec3 pos;
        float a, b, length, scale;
        int kind;
        a = randomFloat() * 0.5f;
        b = randomFloat() * 0.5f;
        sub_10EB90(dword_78B1EC->unk3E8C[0], dword_78B1EC->unk3E84 * 0.04f);
        sub_10EB90(dword_78B1EC->unk3E8C[1], dword_78B1EC->unk3E84 * 0.04f);
        sub_289120(prop);
        dir.x = (dir2.x + dir.x) * 0.5f;
        dir.y = (dir2.y + dir.y) * 0.5f;
        dir.z = (dir2.z + dir.z) * 0.5f;
        length = dir.z * dir.z + dir.y * dir.y + dir.x * dir.x;
        scale = divSqrt(1.0f, length);
        dir.x *= scale;
        dir.y *= scale;
        dir.z *= scale;
        matRotateVec(prop->matrix, &dir);
        pos.x = prop->obj->mtx[10 * 16 + 12];
        pos.y = prop->obj->mtx[10 * 16 + 13];
        pos.z = prop->obj->mtx[10 * 16 + 14];
        matRotateVec(prop->matrix, &pos);
        pos.x += prop->pos.x;
        pos.y += prop->pos.y;
        pos.z += prop->pos.z;
        length = dir.z * dir.z + dir.y * dir.y + dir.x * dir.x;
        scale = divSqrt(1.0f, length);
        dir.x *= scale;
        dir.y *= scale;
        dir.z *= scale;
        kind = sub_288230(&pos);
        sub_288AB0(&pos, &dir, 1, kind);
        pos.x += b;
        pos.y += b;
        pos.z += a;
        sub_288AB0(&pos, &dir, 1, kind);
        pos.x -= a;
        pos.y -= a;
        pos.z -= b;
        sub_288AB0(&pos, &dir, 1, kind);
        pos.x += b;
        pos.y += b;
        pos.z -= b;
        sub_288AB0(&pos, &dir, 1, kind);
    } else if (dword_78B1EC->rider && state == 12 && dword_78B1EC->riderState == 2) {
        Vec3 away, at;
        Prop **rider;
        sub_10EB10(dword_78B1EC->unk3E8C[0], 1.0f, 1.0f);
        sub_10EB10(dword_78B1EC->unk3E8C[1], 1.0f, 1.0f);
        sub_10EB90(dword_78B1EC->unk3E8C[0], dword_78B1EC->unk3E84 * 0.024f);
        sub_10EB90(dword_78B1EC->unk3E8C[1], dword_78B1EC->unk3E84 * 0.024f);
        away.x = randomFloat() * 0.1f - 0.05f;
        away.y = randomFloat() * 0.02f;
        away.z = randomFloat() * 0.1f - 0.05f;
        rider = &dword_78B1EC->rider;
        at.x = randomFloat() * 2.5f - 1.25f + (*rider)->pos.x;
        at.y = (*rider)->pos.y - 3.0f;
        at.z = randomFloat() * 2.5f - 1.25f + dword_78B1EC->rider->pos.z;
        sub_288AB0(&at, &away, 1, 0);
    } else {
        sub_10EB90(dword_78B1EC->unk3E8C[0], 0.0f);
        sub_10EB90(dword_78B1EC->unk3E8C[1], 0.0f);
        if (dword_78B1EC->recs[dword_78B1EC->last].unk18 != 3.4028235e38f)
            dword_78B1EC->last = (dword_78B1EC->last + 1) % 500;
    }
}

int sub_28D0A0(Prop *prop, int event, Damage *hit)
{
    if (dword_79094C == 1)
        return sub_286D30(prop, event, hit);
    return sub_28C560(prop, event, hit);
}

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

/* the arena with the pillars, 0x2E04 bytes: see pillars.h */
void sub_28D6D0(void)
{
    if (byte_7DE455 == 10 && g_numPlayers > 1)
        sub_2A8300(1);
    else
        sub_2A8300(0);
    dword_75F5E8 = memAlloc(0x2E04, 1);
    sub_28D0C0();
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

/* place the parts of the model that carry the beams, and hide those that are broken. Matches because the body of sub_286380 is in sight: see the head of the file */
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

/* FORM UNCERTAIN: glowBrighten, its name and the question inside it are guesses. Retail loads 0.03 in front of the only question (0x28E65C); with the question written out five times it is loaded behind it */
static __inline void glowBrighten(float *glow, int idle)
{
    if (idle)
        glow[0] += 0.03f;
}

int sub_28E650(void)
{
    int i, idle = ARENA->found == 0;
    for (i = 0; i < 5; i++)
        glowBrighten(ARENA->glow[i], idle);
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

/* an axis of a matrix, turned about y by an angle in degrees */
#define TURN_AXIS(to, axis, degrees) { \
    (to).x = (float)cos((degrees) * 3.1415927f / 180.0) * (axis)[0] - (float)sin((degrees) * 3.1415927f / 180.0) * (axis)[2]; \
    (to).y = (axis)[1]; \
    (to).z = (float)sin((degrees) * 3.1415927f / 180.0) * (axis)[0] + (float)cos((degrees) * 3.1415927f / 180.0) * (axis)[2]; \
}

/* the boss: keeps its weapons in place, and walks from cell to cell, fires or raises pillars by its state.
   TURN_AXIS is a guess (the name too): with the cosine and the sine as locals four instructions behind the turns stand elsewhere and a sum in state 10 is made in another register */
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
        TURN_AXIS(ARENA->beams[1].axes[2], turned.m[2], -40.0f)
        PART_MIDDLE(ARENA->beams[2].pos, part, 10)
        matMul(&turned, boss->obj->mtx + 8 * 16, &m);
        COPY_AXIS(ARENA->beams[2].axes[0], turned.m[1])
        COPY_AXIS(ARENA->beams[2].axes[1], turned.m[0])
        COPY_AXIS(ARENA->beams[2].axes[2], turned.m[2])
        TURN_AXIS(ARENA->beams[2].axes[2], turned.m[2], -140.0f)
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

/* see walker53.c */
static __inline float squareRoot(float x)
{
    double root = (float)sqrt(x);
    return (float)root;
}

void sub_2A7B90(Vec3 *source0, Vec3 *source1, Vec3 *source2, float ceiling, int *on);
void sub_2A65A0(void);
static int dword_75F5EC;             /* calls of sub_293100 since the last shot */
static float dword_75F5F0, dword_75F5F4;    /* 0 to 1, until it fires in the states 4 and 5 */
typedef struct Boss14 {         /* 76 bytes */
    int   unk00;
    Vec3  unk04, unk10;
    float unk1C, unk20, unk24, unk28, unk2C;
    int   unk30;
    int   unk34;
    int   unk38;                /* 1 after the first player has been hit */
    float unk3C, unk40;         /* flash: grows to 1, and its strength */
    int   unk44;
    int   unk48;
} Boss14;
ASSERT_SIZE(Boss14, 76);

extern Boss14 *dword_78B1DC;

void sub_293100(Prop *prop);

void sub_292550(void)
{
    dword_78B1DC->unk00 = 0;
    dword_78B1DC->unk04.x = 0.0f;
    dword_78B1DC->unk04.y = 0.0f;
    dword_78B1DC->unk04.z = 0.0f;
    dword_78B1DC->unk10.x = 0.0f;
    dword_78B1DC->unk10.y = 0.0f;
    dword_78B1DC->unk10.z = 0.0f;
    dword_78B1DC->unk1C = 0.0f;
    dword_78B1DC->unk20 = 0.0f;
    dword_78B1DC->unk28 = 0.0f;
    dword_78B1DC->unk40 = 1.0f;
    dword_78B1DC->unk24 = 0.0f;
    dword_78B1DC->unk2C = 0.0f;
    dword_78B1DC->unk30 = 1;
    dword_78B1DC->unk34 = 0;
    dword_78B1DC->unk3C = 0.0f;
    dword_78B1DC->unk38 = 0;
    dword_78B1DC->unk44 = 0;
    dword_78B1DC->unk48 = 0;
}

void sub_292630(void)
{
    dword_78B1DC = memAlloc(sizeof(Boss14), 1);
    sub_292550();
}

void sub_292650(void)
{
    if (!propFindByName('MECH') || !dword_78B1DC || dword_78B1DC->unk48 != 1)
        return;
    if (byte_7DE455 == 10 && g_numPlayers > 1)
        return;
    sub_19D70(1);
    sub_2A7F30(dword_7B0CC0->mtx208, 2.5f);
}

/* turns two groups of its parts: towards a point, back to the heading of the body, or round and round while the laser burns */
void sub_2926B0(Prop *prop)
{
    float pitch = 0.0f, yaw;
    Mtx turn, tilt, old;
    Vec3 at, dir;
    int i;
    if (dword_78B1DC->unk48 == 1) {
        dword_78B1DC->unk28 = prop->heading;
        if (dword_78B1DC->unk28 > dword_78B1DC->unk20) {
            dword_78B1DC->unk20 += dword_78B1DC->unk40;
            if (dword_78B1DC->unk20 > dword_78B1DC->unk28)
                dword_78B1DC->unk20 = dword_78B1DC->unk28;
        } else if (dword_78B1DC->unk20 > dword_78B1DC->unk28) {
            dword_78B1DC->unk20 -= dword_78B1DC->unk40;
            if (dword_78B1DC->unk28 > dword_78B1DC->unk20)
                dword_78B1DC->unk20 = dword_78B1DC->unk28;
        }
    } else if (dword_78B1DC->unk34 && dword_78B1DC->unk38 != 1) {
        dword_78B1DC->unk20 += (dword_78B1DC->unk30 * 1.2f);
        if (dword_78B1DC->unk20 < 0.0f)
            dword_78B1DC->unk20 += 360.0f;
        else if (dword_78B1DC->unk20 > 360.0f)
            dword_78B1DC->unk20 -= 360.0f;
    } else {
        dir.x = dword_78B1DC->unk10.x - dword_78B1DC->unk04.x;
        dir.y = dword_78B1DC->unk10.y - (dword_78B1DC->unk04.y - 5.0f);
        dir.z = dword_78B1DC->unk10.z - dword_78B1DC->unk04.z;
        sub_153CD0(&dir, &pitch, &yaw);
        yaw += 20.0f;
        if (yaw < 0.0f)
            yaw += 360.0f;
        else if (yaw > 360.0f)
            yaw -= 360.0f;
        dword_78B1DC->unk1C = prop->heading;
        dword_78B1DC->unk28 = yaw;
        if (dword_78B1DC->unk20 - dword_78B1DC->unk28 > 180.0f)
            dword_78B1DC->unk20 -= 360.0f;
        else if (dword_78B1DC->unk20 - dword_78B1DC->unk28 < -180.0f)
            dword_78B1DC->unk20 += 360.0f;
        if (dword_78B1DC->unk28 > dword_78B1DC->unk20) {
            dword_78B1DC->unk20 += dword_78B1DC->unk40;
            dword_78B1DC->unk30 = 1;
            if (dword_78B1DC->unk20 > dword_78B1DC->unk28)
                dword_78B1DC->unk20 = dword_78B1DC->unk28;
        } else if (dword_78B1DC->unk20 > dword_78B1DC->unk28) {
            dword_78B1DC->unk20 -= dword_78B1DC->unk40;
            dword_78B1DC->unk30 = -1;
            if (dword_78B1DC->unk28 > dword_78B1DC->unk20)
                dword_78B1DC->unk20 = dword_78B1DC->unk28;
        }
        if (dword_78B1DC->unk38 == 1 && !dword_78B1DC->unk34)
            dword_78B1DC->unk38 = 0;
        else
            pitch = 0.0f;
    }
    yaw = dword_78B1DC->unk20 - prop->heading;
    sub_5CEF0(prop);
    if (dword_78B1DC->unk24 > pitch) {
        dword_78B1DC->unk24 -= 0.5f;
        if (pitch > dword_78B1DC->unk24)
            dword_78B1DC->unk24 = pitch;
    } else if (pitch > dword_78B1DC->unk24) {
        dword_78B1DC->unk24 += 0.5f;
        if (dword_78B1DC->unk24 > pitch)
            dword_78B1DC->unk24 = pitch;
    }
    sub_153440(&turn, yaw * 0.017453292f);
    sub_1533E0(&tilt, dword_78B1DC->unk24 * 0.017453292f);
    at.x = prop->obj->mtx[2 * 16 + 12];
    at.y = prop->obj->mtx[2 * 16 + 13];
    at.z = prop->obj->mtx[2 * 16 + 14];
    prop->obj->mtx[2 * 16 + 12] = 0.0f;
    prop->obj->mtx[2 * 16 + 13] = 0.0f;
    prop->obj->mtx[2 * 16 + 14] = 0.0f;
    matMul(&prop->obj->mtx[2 * 16], &prop->obj->mtx[2 * 16], &tilt);
    prop->obj->mtx[2 * 16 + 12] = at.x;
    prop->obj->mtx[2 * 16 + 13] = at.y;
    prop->obj->mtx[2 * 16 + 14] = at.z;
    old = *(Mtx *)&prop->obj->mtx[2 * 16];
    sub_286380(&prop->obj->mtx[2 * 16], (float *)&old, (float *)&turn);
    for (i = 3; i <= 12; i++) {
        prop->obj->mtx[i * 16 + 12] -= at.x;
        prop->obj->mtx[i * 16 + 13] -= at.y;
        prop->obj->mtx[i * 16 + 14] -= at.z;
        matMul(&prop->obj->mtx[i * 16], &prop->obj->mtx[i * 16], &tilt);
        prop->obj->mtx[i * 16 + 12] += at.x;
        prop->obj->mtx[i * 16 + 13] += at.y;
        prop->obj->mtx[i * 16 + 14] += at.z;
        matMul(&prop->obj->mtx[i * 16], &prop->obj->mtx[i * 16], &turn);
    }
}

#define RANDOM_FLOAT (syncRand() * 2.3283064e-10f)

/* fire from the parts 10 and 16 of the model, scattered a little, at the first player */
void sub_292BF0(Prop *prop)
{
    Prop *target;
    Vec3 left, right, pos, dir, way;
    float m[16], r[16];
    RoomMesh *part;
    float seconds;
    left.x = 2.0f;
    left.y = 0.0f;
    left.z = 0.0f;
    right.x = 2.0f;
    right.y = 0.0f;
    right.z = 0.0f;
    target = g_players[0].prop;
    seconds = dword_78B1DC->unk44 == 1 ? 0.4f : 0.5f;
    sub_A14B0((Mtx *)r, prop, 1, 0);
    part = (RoomMesh *)prop->obj->model + (10 - prop->obj->model->numParts);
    matTransformPoint(prop->obj->mtx + part->matrix * 16, &left);
    matTransformPoint(r, &left);
    pos.x = left.x;
    pos.y = left.y;
    pos.z = left.z;
    matMul(m, prop->obj->mtx + part->matrix * 16, r);
    way.x = m[0];
    way.y = m[1];
    way.z = m[2];
    dir.x = RANDOM_FLOAT * 0.1f + way.x - 0.05f;
    dir.y = RANDOM_FLOAT * 0.1f + way.y - 0.05f;
    dir.z = RANDOM_FLOAT * 0.1f + way.z - 0.05f;
    sub_DFEC0(0, 0, 2.0f, -1, &pos, &dir, -1);
    FIELD(Prop *, sub_EA9C0(11, &pos, &dir, seconds, prop, 0, 6, 0, prop->roomNum, 0x10000E, 22, 0.1f), 0x19C) = target;
    part = (RoomMesh *)prop->obj->model + (16 - prop->obj->model->numParts);
    matTransformPoint(prop->obj->mtx + part->matrix * 16, &right);
    matTransformPoint(r, &right);
    pos.x = right.x;
    pos.y = right.y;
    pos.z = right.z;
    matMul(m, prop->obj->mtx + part->matrix * 16, r);
    way.x = m[0];
    way.y = m[1];
    way.z = m[2];
    dir.x = RANDOM_FLOAT * 0.1f + way.x - 0.05f;
    dir.y = RANDOM_FLOAT * 0.1f + way.y - 0.05f;
    dir.z = RANDOM_FLOAT * 0.1f + way.z - 0.05f;
    sub_DFEC0(0, 0, 2.0f, -1, &pos, &dir, -1);
    FIELD(Prop *, sub_EA9C0(11, &pos, &dir, seconds, prop, 0, 6, 0, prop->roomNum, 0x10000E, 22, 0.1f), 0x19C) = target;
}

/* fire from part 4 of the model */
void sub_292FA0(Prop *prop)
{
    Prop *target;
    Vec3 pos, dir;
    float m[16], r[16];
    RoomMesh *part;
    struct Projectile *shot;
    pos.x = 0.5f;
    pos.y = 0.3f;
    pos.z = 3.5f;
    target = g_players[0].prop;
    sub_A14B0((Mtx *)r, prop, 1, 0);
    part = (RoomMesh *)prop->obj->model + (4 - prop->obj->model->numParts);
    matTransformPoint(prop->obj->mtx + part->matrix * 16, &pos);
    matTransformPoint(r, &pos);
    matMul(m, prop->obj->mtx + part->matrix * 16, r);
    dir.x = m[8] * 0.2f;
    dir.y = m[9] * 0.2f - 1.0f;
    dir.z = m[10] * 0.2f;
    sub_DFEC0(0, 0, 2.0f, -1, &pos, &dir, -1);
    shot = sub_EA9C0(9, &pos, &dir, 1.0f, prop, 0, 6, 0, prop->roomNum, 0x10000E, 22, 0.1f);
    FIELD(Prop *, shot, 0x19C) = target;
}

#define SUM_SQ(x, y, z) (SQ(x) + SQ(y) + SQ(z))
#define TO_FLOAT(x) ((float)(x))
#define LENGTH(x, y, z) TO_FLOAT(sqrt(SUM_SQ(x, y, z)))
/* one axis of a shot: mostly forward, a part towards the target, and a part at random */
#define SPREAD(forward, aim) ((RANDOM_FLOAT * 0.15f + (forward) * 0.7f + (aim) * 0.3f) - 0.075f)

/* every third call: fire from the same two parts towards the point at Boss14.unk10. For the second one the original takes x of the direction for y and z as well */
void sub_293100(Prop *prop)
{
    Vec3 left, right, pos, dir, way, front;
    float m[16], r[16];
    RoomMesh *part;
    float inv;
    left.x = 2.0f;
    left.y = -1.0f;
    left.z = 0.0f;
    right.x = 2.0f;
    right.y = -1.0f;
    right.z = 0.0f;
    dword_78B1DC->unk2C += 1.5f;
    if (dword_78B1DC->unk2C > 90.0f) {
        dword_78B1DC->unk30 = -dword_78B1DC->unk30;
        dword_78B1DC->unk2C = 0.0f;
    }
    dword_75F5EC++;
    if (dword_75F5EC > 2) {
        SoundRequest s;
        sub_A14B0((Mtx *)r, prop, 1, 0);
        part = (RoomMesh *)prop->obj->model + (10 - prop->obj->model->numParts);
        matTransformPoint(prop->obj->mtx + part->matrix * 16, &left);
        matTransformPoint(r, &left);
        pos.x = left.x;
        pos.y = left.y;
        pos.z = left.z;
        way.x = dword_78B1DC->unk10.x - pos.x;
        way.y = dword_78B1DC->unk10.y - pos.y;
        way.z = dword_78B1DC->unk10.z - pos.z;
        inv = 1.0f / LENGTH(way.x, way.y, way.z);
        way.x = inv * way.x;
        way.y = inv * way.y;
        way.z = inv * way.z;
        matMul(m, prop->obj->mtx + part->matrix * 16, r);
        front.x = m[0];
        front.y = m[1];
        front.z = m[2];
        dir.x = SPREAD(front.x, way.x);
        dir.y = SPREAD(front.y, way.y);
        dir.z = SPREAD(front.z, way.z);
        sub_45390(&s);
        s.hasPos = 1;
        s.id = 1255;
        s.pos.x = prop->pos.x;
        s.pos.y = prop->pos.y;
        s.pos.z = prop->pos.z;
        sub_45820(&s);
        sub_DFEC0(0, 0, 1.0f, -1, &pos, &dir, -1);
        sub_EA9C0(4, &pos, &dir, 0.8f, prop, 0, 6, 0, prop->roomNum, 0x10000E, 2, 0.1f);
        part = (RoomMesh *)prop->obj->model + (16 - prop->obj->model->numParts);
        matTransformPoint(prop->obj->mtx + part->matrix * 16, &right);
        matTransformPoint(r, &right);
        pos.x = right.x;
        pos.y = right.y;
        pos.z = right.z;
        way.x = dword_78B1DC->unk10.x - right.x;
        way.y = dword_78B1DC->unk10.y - right.y;
        way.z = dword_78B1DC->unk10.z - right.z;
        inv = 1.0f / LENGTH(way.x, way.y, way.z);
        way.x = inv * way.x;
        matMul(m, prop->obj->mtx + part->matrix * 16, r);
        front.x = m[0];
        front.y = m[1];
        front.z = m[2];
        dir.x = SPREAD(front.x, way.x);
        dir.y = SPREAD(front.y, way.x);
        dir.z = SPREAD(front.z, way.x);
        sub_DFEC0(0, 0, 1.0f, -1, &pos, &dir, -1);
        sub_EA9C0(4, &pos, &dir, 0.8f, prop, 0, 6, 0, prop->roomNum, 0x10000E, 2, 0.1f);
        dword_75F5EC = 0;
    }
}

int sub_293660(Prop *prop)
{
    dword_78B1DC->unk3C += 0.0075f;
    sub_293100(prop);
    if (dword_78B1DC->unk3C > 1.0f) {
        dword_78B1DC->unk3C = 0.0f;
        dword_78B1DC->unk34 = 0;
        return 1;
    }
    return 0;
}

void sub_2936C0(Damage *hit)
{
    hit->target->health -= hit->amount;
    if (hit->target->health < 0.0f)
        hit->target->health = 0.0f;
    if ((Prop *)hit->unk0C == g_players[0].prop) {
        dword_78B1DC->unk38 = 1;
        dword_78B1DC->unk3C = 0.0f;
        dword_78B1DC->unk40 = 1.5f;
    }
}

/* the middle of a part, in the world */
#define PART_CENTRE(prop, n, m, out) { \
    RoomMesh *mesh = (RoomMesh *)(prop)->obj->model + ((n) - (prop)->obj->model->numParts); \
    Vec3 *box = mesh->box2; \
    (out).x = box[1].x - box[0].x; \
    (out).y = box[1].y - box[0].y; \
    (out).z = box[1].z - box[0].z; \
    (out).x = (out).x * 0.5f + box[0].x; \
    (out).y = (out).y * 0.5f + box[0].y; \
    (out).z = (out).z * 0.5f + box[0].z; \
    matTransformPoint((prop)->obj->mtx + mesh->matrix * 16, &(out)); \
    matTransformPoint(m, &(out)); \
}

#define TARGET_DIST (SQ(dword_78B1DC->unk04.x - dword_78B1DC->unk10.x) + SQ(dword_78B1DC->unk04.z - dword_78B1DC->unk10.z))

/* the script of the boss */
void sub_293730(Prop *prop)
{
    Chr *chr = prop->chr;
    Prop *target;
    scriptUpdate(chr);
    target = g_players[0].prop;
    chr->unkB2C = 1.1f;
    dword_78B1DC->unk10.x = target->pos.x;
    dword_78B1DC->unk10.y = target->pos.y;
    dword_78B1DC->unk10.z = target->pos.z;
    dword_78B1DC->unk04.x = prop->pos.x;
    dword_78B1DC->unk04.y = prop->pos.y;
    dword_78B1DC->unk04.z = prop->pos.z;
    chr->flags28 |= 0x4000;
    chr->unkB3C = 0.0f;
    switch (chr->state) {
    case 0:
        dword_78B1DC->unk00 = 1;
        chr->flags28 |= 0x4000000;
        sub_9E720(prop, sub_BC470);
        sub_2A62F0(0.0f, 0.0f, 0.0f, texGetId(771), 1.0f);
        sub_2A65A0();
        prop->maxHealth = prop->health = 55.0f;
        dword_7B0C7C->target = prop;
        scriptSetState(chr, 1);
        break;
    case 1:
        if (!modelIsPlaying(prop, 2055))
            sub_5F460(prop, 2055, 0.0f, 1.0f);
        if (sub_59DD0(prop->obj)) {
            sub_A5CE0(prop, 2, sub_2926B0);
            scriptSetState(chr, 2);
            sub_9E720(prop, sub_2936C0);
            sub_5F460(prop, 2056, 0.0f, 1.425f);
            SCRIPT_GO_TO(chr, sub_9CC40(1134));
        }
        break;
    case 2:
        if (sub_59DB0(prop, 2056)) {
            float dist = TARGET_DIST;
            if (dist < 350.0f && !dword_78B1DC->unk34) {
                if (dist < 64.0f) {
                    dword_78B1DC->unk40 = 1.5f;
                    scriptSetState(chr, 5);
                } else if (dist < 164.0f) {
                    dword_78B1DC->unk34 = 1;
                    dword_78B1DC->unk40 = 1.5f;
                    scriptSetState(chr, 3);
                } else if (dist < 400.0f && RANDOM_FLOAT < 0.5f) {
                    dword_78B1DC->unk40 = 1.5f;
                    scriptSetState(chr, 4);
                } else {
                    dword_78B1DC->unk34 = 1;
                    sub_5F460(prop, 2056, 0.0f, 1.425f);
                }
            } else if (dword_78B1DC->unk44 || RANDOM_FLOAT < 0.25f) {
                dword_78B1DC->unk40 = 1.5f;
                scriptSetState(chr, 4);
            } else
                sub_5F460(prop, 2056, 0.0f, 1.425f);
        }
        if (chr->node == chr->unk684 && !chr->goal && chr->target && chr->unk684 != chr->target->chr->node) {
            int node = chr->target->chr->node;
            if (g_pathNodes[node].pos.z > 230.0f) {
                if (g_pathNodes[node].pos.z < 265.0f) {
                    dword_78B1DC->unk44 = 0;
                    SCRIPT_GO_TO(chr, chr->target->chr->node);
                } else {
                    dword_78B1DC->unk44 = 1;
                    if (g_pathNodes[node].pos.x < 2.0f) {
                        SCRIPT_GO_TO(chr, sub_9CC40(1700));
                    } else if (g_pathNodes[node].pos.x > -2.0f) {
                        SCRIPT_GO_TO(chr, sub_9CC40(1125));
                    } else {
                        SCRIPT_GO_TO(chr, sub_9CC40(1126));
                    }
                }
            } else {
                dword_78B1DC->unk44 = 1;
                if (g_pathNodes[node].pos.x < 2.0f) {
                    SCRIPT_GO_TO(chr, sub_9CC40(1139));
                } else if (g_pathNodes[node].pos.x > -2.0f) {
                    SCRIPT_GO_TO(chr, sub_9CC40(1128));
                } else {
                    SCRIPT_GO_TO(chr, sub_9CC40(1680));
                }
            }
        }
        if (dword_78B1DC->unk34 == 1 && sub_293660(prop) == 1)
            dword_78B1DC->unk34 = 0;
        sub_15D500(prop, chr->unk684);
        sub_15CD00(prop);
        sub_15D470(prop);
        break;
    case 3:
        if (dword_78B1DC->unk34 == 1) {
            if (sub_293660(prop) == 1) {
                float dist = TARGET_DIST;
                if (dist > 164.0f) {
                    sub_5F460(prop, 2056, 0.0f, 1.425f);
                    dword_78B1DC->unk40 = 1.0f;
                    scriptSetState(chr, 2);
                } else if (dist < 64.0f) {
                    dword_78B1DC->unk40 = 1.5f;
                    scriptSetState(chr, 5);
                }
            }
        } else {
            dword_78B1DC->unk3C += 0.01f;
            if (dword_78B1DC->unk3C > 1.0f) {
                dword_78B1DC->unk34 = 1;
                dword_78B1DC->unk3C = 0.0f;
            }
        }
        break;
    case 4:
        dword_75F5F0 += 0.06f;
        if (dword_75F5F0 > 1.0f) {
            sub_292BF0(prop);
            dword_75F5F0 = 0.0f;
            dword_78B1DC->unk40 = 1.0f;
            sub_5F460(prop, 2056, 0.0f, 1.425f);
            scriptSetState(chr, 2);
        }
        break;
    case 5:
        dword_75F5F4 += 0.02f;
        if (dword_75F5F4 > 1.0f) {
            float dist;
            sub_292FA0(prop);
            dword_78B1DC->unk40 = 1.0f;
            dword_75F5F4 = 0.0f;
            dist = TARGET_DIST;
            if (dist > 64.0f) {
                if (dist < 164.0f) {
                    dword_78B1DC->unk34 = 1;
                    dword_78B1DC->unk40 = 1.5f;
                    scriptSetState(chr, 3);
                } else {
                    sub_5F460(prop, 2056, 0.0f, 1.425f);
                    scriptSetState(chr, 2);
                }
            }
        }
        break;
    case 6: {
        float progress = animSlotGetProgress(prop->obj);
        Vec3 a;
        int on[3];
        float r[16];
        on[1] = 1;
        if (progress > 0.9f) {
            Vec3 b, c;
            on[0] = 1;
            on[2] = 1;
            sub_A14B0((Mtx *)r, prop, 1, 0);
            PART_CENTRE(prop, 8, r, c);
            PART_CENTRE(prop, 0, r, b);
            PART_CENTRE(prop, 21, r, a);
            sub_2A7B90(&c, &b, &a, 61.0f, on);
        } else {
            on[2] = 0;
            if (progress > 0.5f) {
                Vec3 b, c;
                on[0] = 1;
                a.x = 0.0f;
                a.y = 0.0f;
                a.z = 0.0f;
                sub_A14B0((Mtx *)r, prop, 1, 0);
                PART_CENTRE(prop, 8, r, b);
                PART_CENTRE(prop, 0, r, c);
                sub_2A7B90(&b, &c, &a, 61.0f, on);
            } else {
                Vec3 b, c;
                on[0] = 0;
                a.x = 0.0f;
                a.y = 0.0f;
                a.z = 0.0f;
                b.x = 0.0f;
                b.y = 0.0f;
                b.z = 0.0f;
                sub_A14B0((Mtx *)r, prop, 1, 0);
                PART_CENTRE(prop, 0, r, c);
                sub_2A7B90(&a, &c, &b, 61.0f, on);
            }
        }
        if (dword_53A3C8[chr->type48].unk24 < 3.5f)
            dword_53A3C8[chr->type48].unk24 += 0.075f;
        if (sub_59DD0(prop->obj)) {
            sub_462B0(0);
            sub_2274C0(2, 0.5f);
            dword_7B0C7C->target = 0;
        }
        break;
    }
    }
}

int sub_294520(Prop *prop, int event, Damage *hit)
{
    Chr *chr, *who;
    int i;
    int result = 0;
    switch (event) {
    case 1:
        result = -1;
        break;
    case 2:
        chr = prop->chr;
        who = 0;
        if (chr->state != 6) {
            SoundRequest s;
            if (hit && hit->weapon && hit->weapon->kind == 8)
                who = hit->weapon->chr;
            sub_238E00(who, chr);
            for (i = 0; i < g_numPlayers; i++) {
                float x = prop->pos.x - g_players[i].unk0A8, z = prop->pos.z - g_players[i].unk0B0;
                float dist = squareRoot(x * x + z * z);
                if (dist < 70.0f) {
                    float near = (70.0f - dist) * (1.0f / 70.0f);
                    playerSetShake(g_players, near * 0.3f, near * 0.7f, near * 0.15f);
                    g_players->unkFBC = 1.5f;
                    g_players->unkFC0 = near > 0.8f ? 0.8f : near;
                }
            }
            dword_78B1DC->unk48 = 1;
            sub_45390(&s);
            s.range = 150.0f;
            s.volume = 1.5f;
            s.hasPos = 1;
            s.id = 1258;
            s.pos.x = prop->pos.x;
            s.pos.y = prop->pos.y;
            s.pos.z = prop->pos.z;
            sub_45820(&s);
            sub_5F460(prop, 2057, 0.0f, 1.0f);
            askState(chr, 6);
            sub_11E7B0(prop, 3.0f, 0);
        }
        result = -1;
        break;
    case 7:
        return -1;
    }
    return result;
}

void sub_29CE00(void)
{
    Vec3 v;
    if (!dword_78B1EC || dword_78B1EC->unk3E88 != 1)
        return;
    if (dword_79094C == 1) {
        sub_19D70(1);
        sub_2A7F30(dword_7B0CC0->mtx208, 2.5f);
    } else if (dword_78B1EC->unk4BD0) {
        sub_19D70(1);
        sub_2A7F30(dword_7B0CC0->mtx208, 1.75f);
        if (dword_78B1EC->unk4BD8) {
            if (dword_78B1EC->state == 7) {
                v.x = -11.28f;
                v.y = -83.8f;
                v.z = 55.6f;
                sub_28BA60(&v, 20.0f, 0);
            } else
                sub_28BA60(&dword_78B1EC->unk4BD8->pos, 20.0f, 1);
        }
    }
}

/* the middle of the second box of a part of the model, in the world, as in boss81.cpp. The arena has a macro of this name of its own */
#undef PART_MIDDLE
#define PART_PLACE(out, part, number) { \
    Vec3 *box; \
    part = (RoomMesh *)prop->obj->model + (number - prop->obj->model->numParts); \
    box = part->box2; \
    (out).x = box[1].x - box[0].x; \
    (out).y = box[1].y - box[0].y; \
    (out).z = box[1].z - box[0].z; \
    (out).x = (out).x * 0.5f + box[0].x; \
    (out).y = (out).y * 0.5f + box[0].y; \
    (out).z = (out).z * 0.5f + box[0].z; \
    matTransformPoint(prop->obj->mtx + part->matrix * 16, &(out)); \
    matTransformPoint(m, &(out)); \
}
#define PART_MIDDLE(out, number) { \
    RoomMesh *mesh; \
    PART_PLACE(out, mesh, number) \
}

/* 0xB2C of Chr follows a value for each state, as in boss81.cpp */
#define APPROACH(low, high) { \
    if (chr->unkB2C < low) \
        chr->unkB2C += 0.015f; \
    else if (chr->unkB2C > high) \
        chr->unkB2C -= 0.015f; \
}

/* moves a coordinate of the boss back to its place */
#define RETURN_TO(x, place) { \
    if (x < place) { \
        x += 0.03f; \
        if (x > place) \
            x = place; \
    } else if (x > place) { \
        x -= 0.03f; \
        if (x < place) \
            x = place; \
    } \
}

#define FREE_PROP(p) { \
    if (dword_78B1EC->p) \
        propFree(dword_78B1EC->p); \
    dword_78B1EC->p = 0; \
}

#define BONE(n) (prop->obj->mtx + (n) * 16)
#define PLAYS(n) (anim0 == (n) || anim1 == (n))

/* the boss of level 1, every tick */
void sub_29CEF0(Prop *prop)
{
    Chr *chr = prop->chr;
    float m[16];
    Vec3 up, pos;
    Vec3 *place;

    sub_15E120(chr, 1);
    takeNextState(chr);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    sub_A14B0((Mtx *)m, prop, 1, 0);
    PART_MIDDLE(pos, 41)
    sub_287E20(prop, &pos);
    sub_28C640(prop);
    sub_288030();
    sub_287630(prop);
    prop->pos.y = 0.0f;
    sub_2895A0(prop);
    switch (chr->state) {
    case 0:
        sub_288B80();
        dword_78B1EC->beam.power = 0.0f;
        dword_78B1EC->beam.state = 2;
        dword_78B1EC->unk3E88 = 1;
        sub_2A62F0(3.0f, 1.5f, 0.0f, texGetId(771), 1.0f);
        prop->maxHealth = prop->health = 40.0f;
        dword_7B0C7C->target = prop;
        prop->unk268 = messageAlloc();
        sub_12C830(prop->unk268, prop);

        emitterDefInit(&dword_78B1EC->emitterDef, 0, 1, 1, 0.7f, 653, 0, 1.0f);
        sub_111680(0x64000000, 0, 0x28140A00, 1.0f, 0.0f, 0.0f, 0.6f);
        sub_1117D0(0x32140A00, 1e-10f);
        sub_111920(0.01f, 0.75f, 0.3f, 2.1f);
        sub_1117F0(2.0f, 2.0f, 0.5f, 0.1f, 1.0f, 4.0f);
        sub_111960(50.0f);
        particleDefInit(&dword_78B1EC->particleDef, (int)&dword_78B1EC->emitterDef, 0, 0x4000, 1.0f, 0.0f, 0.5f);
        sub_111510(5.0f, 0.0f, 60.0f, 0.0f);
        sub_1114F0(5.0f, 0.0f);
        place = &prop->pos;
        emitterHandleInit(&dword_78B1EC->beam.emitter);
        sub_111AE0(&dword_78B1EC->beam.emitter, &dword_78B1EC->particleDef, 0x1000, place, &up);
        sub_10EB70(1.0f);
        sub_10EAE0(1.0f, 1.0f);

        emitterDefInit(&dword_78B1EC->fireDef, 0, 0, 1, 0.7f, 771, 0, 1.0f);
        sub_111680(0x0C0C0C00, 0x40404000, 0x30303000, 0.35f, 0.1f, 0.1f, 0.6f);
        sub_1117D0(0x20202000, 1e-10f);
        sub_111860(180.0f, 360.0f, 0.02f, 0.02f);
        sub_111920(0.01f, 0.75f, -2.1f, 0.1f);
        sub_1117F0(1.0f, 1.0f, 2.0f, 0.1f, 1.0f, 4.0f);
        sub_111960(150.0f);
        particleDefInit(&dword_78B1EC->fireParticle, (int)&dword_78B1EC->fireDef, 0, 0x20000000, 1.0f, 0.0f, 0.5f);
        sub_111510(5.0f, 0.0f, 60.0f, 0.0f);
        sub_1114F0(5.0f, 0.0f);
        emitterHandleInit(&dword_78B1EC->fire);
        sub_111AE0(&dword_78B1EC->fire, &dword_78B1EC->fireParticle, 0x1000, place, &up);
        sub_10EB90(dword_78B1EC->fire, 0.0f);

        emitterHandleInit(&dword_78B1EC->unk3E8C[0]);
        emitterHandleInit(&dword_78B1EC->unk3E8C[1]);
        sub_1D5E70((int *)&dword_78B1EC->unk3E8C[0], place, sub_378400((void (*)(void))sub_288BD0, 1), 2.0f);
        setActive(prop, 1);
        sub_58C50(prop->obj, 0x3C000000, 425);
        chr->unk9DC = -1;
        chr->unkB2C = 0.0f;
        sub_9E720(prop, sub_BC470);
        sub_A5CE0(prop, 2, sub_286430);
        chr->flags28 |= 0x4000000;
        sub_5F460(prop, 412, 0.0f, 1.0f);
        setState(chr, 1);
        break;
    case 1:
        prop->flags |= 1;
        if (sub_2875F0(prop)) {
            dword_78B1EC->turnMode = 1;
            sub_286F30(prop);
            sub_9E720(prop, sub_289690);
        }
        break;
    case 2: {
        int anim0 = prop->obj->slot[0].anim;
        int anim1 = prop->obj->slot[1].anim;
        sub_2A6650(BONE(10), m, &prop->pos, 0);
        if (PLAYS(413)) {
            APPROACH(0.99f, 1.01f)
        } else if (PLAYS(418)) {
            float t = animSlotGetProgress(prop->obj);
            if (t < 0.3f) {
                APPROACH(0.59000003f, 0.61f)
            } else {
                APPROACH(0.19f, 0.21000001f)
                if (t > 0.5f && t < 0.65f) {
                    Vec3 at;
                    PART_MIDDLE(at, 30)
                    emitterSetPos(dword_78B1EC->fire, &at);
                    sub_10EB90(dword_78B1EC->fire, 0.75f);
                } else
                    sub_10EB90(dword_78B1EC->fire, 0.0f);
            }
        } else if (PLAYS(417)) {
            float t = animSlotGetProgress(prop->obj);
            if (t < 0.9f) {
                if (t > 0.33f && t < 0.525f) {
                    Vec3 at;
                    PART_MIDDLE(at, 30)
                    emitterSetPos(dword_78B1EC->fire, &at);
                    sub_10EB90(dword_78B1EC->fire, 0.75f);
                } else
                    sub_10EB90(dword_78B1EC->fire, 0.0f);
                APPROACH(0.09f, 0.11f)
            } else
                APPROACH(0.29f, 0.31f)
        } else if (PLAYS(414)) {
            float t = animSlotGetProgress(prop->obj);
            APPROACH(0.09f, 0.11f)
            if (t > 0.45f && t < 0.65f) {
                Vec3 foot, at;
                PART_MIDDLE(foot, 30)
                at.x = syncRand() * 2.3283064e-10f + foot.x - 0.5f;
                at.y = foot.y;
                at.z = syncRand() * 2.3283064e-10f + foot.z - 0.5f;
                if (at.x < 0.0f)
                    at.x -= 1.0f;
                else
                    at.x += 1.0f;
                if (at.z < 0.0f)
                    at.z -= 1.0f;
                else
                    at.z += 1.0f;
                emitterSetPos(dword_78B1EC->fire, &at);
                sub_10EB90(dword_78B1EC->fire, 1.0f);
                if (t > 0.55f && t < 0.6f) {
                    float strength = 0.1f;
                    int i;
                    for (i = 0; i < sub_1CDAE0(); i++) {
                        float dx = g_players[i].prop->pos.x - foot.x;
                        float dz = g_players[i].prop->pos.z - foot.z;
                        float distance = dz * dz + dx * dx;
                        if (distance < 400.0f)
                            strength += (20.0f - (float)sqrt(distance)) * 0.05f;
                        playerSetShake(&g_players[i], strength * 0.5f, strength, strength * 0.2f);
                        g_players[i].unkFBC = 2.75f;
                        g_players[i].unkFC0 = strength > 0.9f ? 0.9f : strength;
                    }
                }
            } else
                sub_10EB90(dword_78B1EC->fire, 0.0f);
        } else if (dword_5208B8[chr->unk9DC] == 3) {
            APPROACH(-0.01f, 0.01f)
        } else if (dword_5208B8[chr->unk9DC] == 4) {
            APPROACH(0.99f, 1.01f)
        } else if (PLAYS(415)) {
            APPROACH(1.49f, 1.51f)
        } else
            chr->unkB2C = 1.0f;
        sub_159150(prop, &dword_78B1EC->aim[dword_78B1EC->beam.target], 0);
        if (sub_59DD0(prop->obj))
            sub_286F30(prop);
        break;
    }
    case 3:
        sub_2A6650(BONE(10), m, &prop->pos, 2);
        APPROACH(0.49f, 0.51f)
        sub_158DB0(prop, 0);
        if (sub_59DB0(prop, 419)) {
            if (!modelIsPlaying(prop, 420))
                sub_5F460(prop, 420, 0.0f, 1.0f);
            setState(chr, 4);
        }
        break;
    case 4: {
        float t = animSlotGetProgress(prop->obj);
        if (t < 0.8f)
            sub_2A6650(BONE(10), m, &prop->pos, 2);
        else
            sub_2A6650(BONE(10), m, &prop->pos, 1);
        if (t < 0.15f) {
            APPROACH(0.49f, 0.51f)
        } else {
            APPROACH(0.24f, 0.26f)
            dword_78B1EC->turnMode = 0;
            if (sub_59DB0(prop, 420) && !modelIsPlaying(prop, 419)) {
                sub_286F30(prop);
                chr->unkB2C = 0.0f;
            }
        }
        sub_158DB0(prop, 0);
        break;
    }
    case 5: {
        float t = animSlotGetProgress(prop->obj);
        APPROACH(-0.01f, 0.01f)
        if (!modelIsPlaying(prop, 421)) {
            if (t < 0.8f)
                sub_2A6650(BONE(10), m, &prop->pos, 2);
            else
                sub_2A6650(BONE(10), m, &prop->pos, 1);
        } else
            sub_2A6650(BONE(10), m, &prop->pos, 0);
        if (sub_59DB0(prop, 421) || sub_59DB0(prop, 419))
            sub_286F30(prop);
        break;
    }
    case 6:
        sub_2A6650(BONE(10), m, &prop->pos, 0);
        if (sub_59DB0(prop, 422)) {
            dword_7B0C7C->target = 0;
            sub_2274C0(3, 0.0f);
            sub_15DDA0(prop);
        }
        break;
    }
}

/* the boss of level 17, every tick */
void sub_29E0A0(Prop *prop)
{
    Chr *chr = prop->chr;
    float m[16], turned[16];
    Vec3 middle, pivot, rot, muzzle;
    RoomMesh *part;
    float t, amount;        /* amount: how far the middle goes back, then what the state needs */
    int i;

    sub_15E120(chr, 1);
    takeNextState(chr);
    sub_A14B0((Mtx *)m, prop, 1, 0);
    PART_MIDDLE(middle, 13)
    PART_PLACE(pivot, part, 17)
    matMul(turned, prop->obj->mtx + part->matrix * 16, m);
    dword_78B1EC->axes[0].x = turned[8];
    dword_78B1EC->axes[0].y = turned[9];
    dword_78B1EC->axes[0].z = turned[10];
    dword_78B1EC->axes[1].x = turned[4];
    dword_78B1EC->axes[1].y = turned[5];
    dword_78B1EC->axes[1].z = turned[6];
    dword_78B1EC->axes[2].x = turned[0];
    dword_78B1EC->axes[2].y = turned[1];
    dword_78B1EC->axes[2].z = turned[2];
    if (chr->state == 11) {
        t = animSlotGetProgress(prop->obj);
        amount = 1.25f - (t > 0.5f ? 1.0f - t : t);
    } else
        amount = 1.25f;
    middle.x = pivot.x - dword_78B1EC->axes[2].x * amount;
    middle.y = pivot.y - dword_78B1EC->axes[2].y * amount;
    middle.z = pivot.z - dword_78B1EC->axes[2].z * amount;
    dword_78B1EC->middle.x = middle.x;
    dword_78B1EC->middle.y = middle.y;
    dword_78B1EC->middle.z = middle.z;
    PART_MIDDLE(muzzle, 41)
    sub_287E20(prop, &muzzle);
    sub_2895A0(prop);
    if (dword_78B1EC->unk3E88) {
        if (chr->state < 14)
            dword_78B1EC->unk423C += (1.0f / dword_4E8CEC) * dword_4E7948;
        sub_28CA40(prop);
        sub_288540();
        sub_289F30();
        sub_28AAA0(prop);
        sub_28B780(chr);
        if (dword_78B1EC->unk4270) {
            prop->health = dword_78B1EC->health;
            if (dword_78B1EC->health <= 0.0f && chr->state != 14 && chr->state != 15) {
                setState(chr, 14);
            } else {
                dword_78B1EC->unk4270->pos.x = middle.x;
                dword_78B1EC->unk4270->pos.y = middle.y;
                dword_78B1EC->unk4270->pos.z = middle.z;
                sub_153CD0(&dword_78B1EC->axes[2], &dword_78B1EC->unk4270->unk0C0, &dword_78B1EC->unk4270->heading);
                if (dword_78B1EC->unk4270->heading < 0.0f)
                    dword_78B1EC->unk4270->heading += 360.0f;
                dword_78B1EC->unk4270->unk0C0 *= -1.0f;
                dword_78B1EC->unk4270->unk0C0 += 90.0f;
                if (dword_78B1EC->unk4270->unk0C0 < 0.0f)
                    dword_78B1EC->unk4270->unk0C0 += 360.0f;
                dword_78B1EC->unk4270->unk0C4 = dword_78B1EC->unk4270->heading;
            }
        }
        dword_78B1EC->rider = sub_15BA10('PRJB');
        if (dword_78B1EC->rider && !dword_78B1EC->riderState) {
            dword_78B1EC->riderState = 2;
            dword_78B1EC->rider->roomNum = g_players[0].unkF54;
        }
        if (chr->state > 1) {
            sub_158DB0(prop, 0);
            prop->timer = dword_78B1EC->unk423C;
        }
        if (dword_78B1EC->unk4270) {
            for (i = 0; i < 2; i++) {
                if (dword_78B1EC->hits[i]) {
                    Vec3 v;
                    float scale;
                    v.x = dword_78B1EC->hits[i]->x - middle.x;
                    v.y = dword_78B1EC->hits[i]->y - middle.y;
                    v.z = dword_78B1EC->hits[i]->z - middle.z;
                    scale = 0.05f / (float)sqrt((v.x * v.x) + (v.y * v.y) + (v.z * v.z));
                    dword_78B1EC->hitDirs[i].x = scale * v.x;
                    dword_78B1EC->hitDirs[i].y = scale * v.y;
                    dword_78B1EC->hitDirs[i].z = scale * v.z;
                }
            }
            sub_2A7090(BONE(10), m, dword_78B1EC->hits[0], dword_78B1EC->hits[1], &dword_78B1EC->hitDirs[0], &dword_78B1EC->hitDirs[1], 1);
        } else
            sub_2A7090(BONE(10), m, 0, 0, 0, 0, 0);
    }
    switch (chr->state) {
    case 0: {
        Vec3 v;
        int nodes[13] = { 1205, 1206, 1207, 1208, 1209, 1210, 1211, 1212, 1213, 1214, 1215, 1216, 1217 };
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        rot.x = 0.0f;
        rot.y = 0.0f;
        rot.z = 0.0f;
        prop->pos.x = -11.8f;
        prop->pos.y = -100.279f;
        prop->pos.z = 56.295f;
        prop->flags |= 1;
        for (i = 0; i < 13; i++)
            dword_78B1EC->nodes[i] = sub_9CC40(nodes[i]);
        dword_78B1EC->unk3E88 = 1;
        prop->maxHealth = prop->health = 8.0f;
        dword_78B1EC->unk4BD0 = prop;
        dword_7B0C7C->target = prop;
        prop->unk268 = messageAlloc();
        sub_12C830(prop->unk268, prop);
        sub_9E720(prop, sub_BC470);
        chr->unk9DC = -1;
        prop->heading = prop->unk0C4 = 0.0f;
        dword_78B1EC->unk4BCC = propCreate(585, &prop->pos, &v, 0, 0);
        dword_78B1EC->unk4BCC->flags |= 0x70;
        dword_78B1EC->beam.power = 0.0f;
        dword_78B1EC->beam.state = 2;

        emitterDefInit(&dword_78B1EC->emitterDef, 0, 1, 1, 0.7f, 653, 0, 1.0f);
        sub_111680(0x64000000, 0, 0x28140A00, 1.0f, 0.0f, 0.0f, 0.6f);
        sub_1117D0(0x32140A00, 1e-10f);
        sub_111920(0.01f, 0.75f, 0.3f, 2.1f);
        sub_1117F0(2.0f, 2.0f, 0.5f, 0.1f, 1.0f, 4.0f);
        sub_111960(50.0f);
        particleDefInit(&dword_78B1EC->particleDef, (int)&dword_78B1EC->emitterDef, 0, 0x4000, 1.0f, 0.0f, 0.5f);
        sub_111510(5.0f, 0.0f, 60.0f, 0.0f);
        sub_1114F0(5.0f, 0.0f);
        emitterHandleInit(&dword_78B1EC->beam.emitter);
        sub_111AE0(&dword_78B1EC->beam.emitter, &dword_78B1EC->particleDef, 0x1000, &prop->pos, &v);
        sub_10EB70(1.0f);
        sub_10EAE0(1.0f, 1.0f);

        dword_78B1EC->smoke = sub_378400((void (*)(void))sub_289080, 6);
        for (i = 0; i < 6; i++) {
            emitterHandleInit(&dword_78B1EC->parts[i].emitters[0]);
            emitterHandleInit(&dword_78B1EC->parts[i].emitters[1]);
            sub_1D5E70((int *)&dword_78B1EC->parts[i].emitters[0], &prop->pos, dword_78B1EC->smoke + i, 0.3f);
        }
        emitterHandleInit(&dword_78B1EC->unk3E8C[0]);
        emitterHandleInit(&dword_78B1EC->unk3E8C[1]);
        sub_1D5E70((int *)&dword_78B1EC->unk3E8C[0], &prop->pos, sub_378400((void (*)(void))sub_288E20, 1), 2.0f);
        sub_2A62F0(3.0f, 1.5f, 0.0f, texGetId(771), 2.0f);
        sub_2A65F0(24);
        prop->state = -1;
        prop->flags &= ~0x61;
        dword_78B1EC->unk4BDC = propCreate(587, &middle, &rot, 0, 0);
        sub_A5CE0(prop, 12, sub_28C4A0);
        sub_A2C00(dword_78B1EC->unk4BDC, prop->unk074, 1, -1, 1);
        dword_78B1EC->unk4BDC->unk134[3] = 90.0f;
        dword_78B1EC->unk4BDC->unk134[4] = 90.0f;
        dword_78B1EC->turnMode = 1;
        dword_78B1EC->unk423C = 0.0f;
        dword_78B1EC->action = actionFind('NMME');
        if (!sub_234270(dword_78B1EC->action))
            sub_5F460(prop, 571, 0.0f, 0.9945f);
        setState(chr, 1);
        return;
    }
    case 1:
        rot.x = 1.0f;
        rot.y = 1.0f;
        rot.z = 1.0f;
        t = animSlotGetProgress(prop->obj);
        prop->flags |= 1;
        if (!dword_78B1EC->unk4270 && t > 0.315f) {
            dword_78B1EC->unk4270 = propCreate(586, &middle, &rot, 0, 0);
            dword_78B1EC->unk4270->unk032 = 2;
            dword_78B1EC->unk4270->flags |= 0x10;
            dword_78B1EC->unk4270->roomNum = g_players[0].unkF54;
            sub_9E720(dword_78B1EC->unk4270, sub_28C2F0);
        }
        if (sub_234270(dword_78B1EC->action)) {
            Vec3 v, none, place;
            v.x = -11.28f;
            v.y = -77.8f;
            v.z = 55.6f;
            none.x = 0.0f;
            none.y = 0.0f;
            none.z = 0.0f;
            dword_78B1EC->unk4BD8 = propCreate(582, &v, &none, 0, 0);
            dword_78B1EC->unk4BD8->unk032 = 2;
            sub_A5CE0(dword_78B1EC->unk4BD8, 2, sub_28C1C0);
            sub_A5CE0(prop, 2, sub_289720);
            sub_A5CE0(dword_78B1EC->unk4BCC, 2, sub_289E20);
            sub_A5CE0(dword_78B1EC->unk4BCC, 4, sub_28C540);
            dword_78B1EC->state = 1;
            dword_78B1EC->unk423C = 0.0f;
            dword_78B1EC->beam.state = 0;
            sub_5F460(prop, 578, 0.0f, 1.0f);
            setState(chr, 6);
            if (!dword_78B1EC->unk4270) {
                place.x = -3.68f;
                place.y = -96.88f;
                place.z = 58.8f;
                dword_78B1EC->unk4270 = propCreate(586, &place, &rot, 0, 0);
                dword_78B1EC->unk4270->unk032 = 2;
                dword_78B1EC->unk4270->flags |= 0x10;
                dword_78B1EC->unk4270->roomNum = g_players[0].unkF54;
                sub_9E720(dword_78B1EC->unk4270, sub_28C2F0);
            }
            sub_A5CE0(dword_78B1EC->unk4270, 3, sub_28C390);
            if (dword_78B1EC->rider) {
                dword_78B1EC->rider->roomNum = g_players[0].unkF54;
                dword_78B1EC->rider->pos.x = v.x;
                dword_78B1EC->rider->pos.y = v.y + 2.75f;
                dword_78B1EC->rider->pos.z = v.z + 1.1f;
            }
            prop->state = 1;
        }
        return;
    case 2:
        if (sub_59DD0(prop->obj)) {
            sub_5F460(prop, 573, 0.0f, 1.0f);
            setState(chr, 3);
        }
        return;
    case 3:
        if (sub_59DD0(prop->obj)) {
            sub_5F460(prop, 574, 0.33f, 1.0f);
            setState(chr, 2);
        }
        return;
    case 4:
        APPROACH(0.99f, 1.01f)
        if (sub_59DD0(prop->obj)) {
            sub_5F460(prop, dword_78B1EC->thenAnim, 0.0f, 1.0f);
            if (dword_78B1EC->thenState != chr->state) {
                chr->prevState = chr->state;
                chr->state = dword_78B1EC->thenState;
                chr->stateTime = 0.0f;
                chr->nextState = chr->state;
            }
            if (dword_78B1EC->thenState == 6)
                dword_78B1EC->beam.state = 0;
        }
        return;
    case 5:
        APPROACH(-0.01f, 0.01f)
        if (sub_59DD0(prop->obj)) {
            sub_5F460(prop, 574, 0.33f, 1.0f);
            setState(chr, 7);
        }
        return;
    case 6:
        APPROACH(1.49f, 1.51f)
        if (sub_59DD0(prop->obj)) {
            sub_5F460(prop, 572, 0.0f, 1.0f);
            setState(chr, 4);
            dword_78B1EC->thenState = 10;
            dword_78B1EC->thenAnim = 573;
        }
        return;
    case 8:
        prop->unk0C4 += 0.4f;
        prop->heading += 0.4f;
        if (sub_59DD0(prop->obj)) {
            if (dword_78B1EC->unk4BC8 == 0.0f) {
                dword_78B1EC->unk4BC8 = 360.0f;
                setState(chr, 3);
            }
        }
        return;
    case 7:
        amount = animSlotGetProgress(prop->obj);
        if (amount > 0.1f) {
            APPROACH(0.49f, 0.51f)
        } else {
            APPROACH(-0.01f, 0.01f)
        }
        sub_153C60(&rot, 0.0f, prop->unk0C4);
        if (amount < 0.8f) {
            if (amount > 0.4f)
                amount = 0.4f - (0.4f - amount) * 0.5f;
            amount = (float)sqrt(amount);
            rot.x = rot.x * amount * 4.0f;
            rot.z = rot.z * amount * 4.0f;
            prop->pos.x = -11.8f - rot.x;
            prop->pos.y = -100.279f;
            prop->pos.z = 56.295f - rot.z;
        }
        if (sub_59DD0(prop->obj)) {
            sub_5F460(prop, 576, 0.0f, 1.0f);
            setState(chr, 11);
        }
        return;
    case 10:
        APPROACH(-0.01f, 0.01f)
        sub_28A0A0(prop);
        sub_5F460(prop, 573, 0.0f, 1.0f);
        setState(chr, 5);
        return;
    case 12:
        t = animSlotGetProgress(prop->obj);
        APPROACH(-0.01f, 0.01f)
        if (dword_78B1EC->rider && dword_78B1EC->riderState == 2 && t > 0.228f) {
            if (modelIsPlaying(prop, 575)) {
                dword_78B1EC->rider->pos.x = -12.73f;
                dword_78B1EC->rider->pos.y = -106.5f;
                dword_78B1EC->rider->pos.z = 62.42f;
                dword_78B1EC->riderState = 1;
                dword_78B1EC->state = 7;
            }
        }
        if (dword_78B1EC->state == 7) {
            dword_78B1EC->unk4BD8->pos.x = pivot.x;
            dword_78B1EC->unk4BD8->pos.y = pivot.y;
            dword_78B1EC->unk4BD8->pos.z = pivot.z;
        }
        if (sub_59DD0(prop->obj)) {
            if (modelIsPlaying(prop, 575)) {
                setState(chr, 16);
            } else {
                sub_5F460(prop, 575, 0.0f, 1.0f);
                if (g_numPlayers == 1)
                    sub_21AA0(1387, (int)(dword_4E8CEC * 1.7f), 200.0f, 1.0f, 2.5f, sub_A5A60(prop));
            }
        }
        return;
    case 13:
        if (sub_59DD0(prop->obj))
            sub_5F460(prop, 572, 0.33f, 1.0f);
        return;
    case 11:
        amount = (1.0f - absFloat(chr->unkAE0 * 0.0055555557f)) * 0.6f;
        t = animSlotGetProgress(prop->obj);
        APPROACH(-0.01f, 0.01f)
        if (t > 0.25f) {
            if (t < 0.5f) {
                t += 0.5f;
                amount = (t * t) * amount;
                playerSetShake(g_players, amount * 0.5f, amount, amount * 0.2f);
            } else if (t < 0.9f) {
                t = 1.5f - t;
                amount = (t * t) * amount;
                playerSetShake(g_players, amount * 0.5f, amount, amount * 0.2f);
            }
            if (t > 0.8f) {
                RETURN_TO(prop->pos.x, -11.8f)
                RETURN_TO(prop->pos.z, 56.295f)
            }
        }
        if (sub_59DD0(prop->obj)) {
            setState(chr, 4);
            dword_78B1EC->thenState = 6;
            dword_78B1EC->thenAnim = 578;
            dword_78B1EC->unk4238 = 0.0f;
            prop->pos.x = -11.8f;
            prop->pos.y = -100.279f;
            prop->pos.z = 56.295f;
        }
        return;
    case 14:
        if (!modelIsPlaying(prop, 577)) {
            sub_EFBD0(21, 23, &dword_78B1EC->unk4270->pos, 0, 0, 0, 0.0f, 1);
            sub_5F460(prop, 577, 0.0f, 1.0f);
            sub_21C10(1384, 100.0f, 2.0f, sub_A5A60(prop));
            propFree(dword_78B1EC->unk4270);
            dword_78B1EC->unk4270 = 0;
        }
        if (sub_59DB0(prop, 577)) {
            for (i = 0; i < 6; i++) {
                if (dword_78B1EC->parts[i].state > 0) {
                    sub_EFBD0(27, 23, &dword_78B1EC->parts[i].prop->pos, 0, 0, 0, 0.0f, 1);
                    dword_78B1EC->parts[i].state = 0;
                }
                sub_15DDA0(dword_78B1EC->parts[i].prop);
                dword_78B1EC->parts[i].prop = 0;
            }
            dword_7B0C7C->target = 0;
            sub_2274C0(2, 0.0f);
            dword_78B1EC->state = 5;
            setState(chr, 15);
        }
        return;
    case 16:
        for (i = 0; i < 6; i++) {
            if (!dword_78B1EC->parts[i].state) {
                sub_15DDA0(dword_78B1EC->parts[i].prop);
                dword_78B1EC->parts[i].prop = 0;
            }
        }
        dword_7B0C7C->target = 0;
        FREE_PROP(unk4BDC)
        FREE_PROP(unk4BD8)
        FREE_PROP(unk4BCC)
        sub_212160(0);
        sub_15DDA0(prop);
        return;
    case 15:
        if (dword_78B1EC->state == 6) {
            FREE_PROP(unk4BDC)
            FREE_PROP(unk4BD8)
            FREE_PROP(unk4BCC)
            dword_78B1EC->unk3E88 = 0;
            sub_15DDA0(prop);
        }
        return;
    }
}

void sub_29FE00(Prop *prop)
{
    if (dword_79094C == 1)
        sub_29CEF0(prop);
    else
        sub_29E0A0(prop);
}
