/* 0x286380 - 0x28D0C0 and 0x29CE00 - 0x29FE20, boss of levels 1 and 17 */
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

/* the middle of the second box of a part of the model, in the world, as in boss81.cpp */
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

static __forceinline void setState(Chr *chr, int state)
{
    if (chr->state == state)
        return;
    chr->prevState = chr->state;
    chr->state = state;
    chr->stateTime = 0.0f;
    chr->nextState = state;
}

/* take over the state asked for, as in boss81.cpp */
static __forceinline void takeNextState(Chr *chr)
{
    if (chr->nextState >= 0) {
        if (chr->nextState != chr->state) {
            chr->stateTime = 0.0f;
            chr->prevState = chr->state;
            chr->state = chr->nextState;
        }
        chr->nextState = -1;
    }
    if (chr->flags2C & 0x80)
        chr->unkA90 += (1.0f / dword_4E8CEC) * dword_4E794C;
    else
        chr->unkA90 = 0.0f;
}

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
